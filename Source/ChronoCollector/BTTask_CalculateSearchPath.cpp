#include "BTTask_CalculateSearchPath.h"
#include "TacticalAIStats.h"
#include "TacticalMemoryComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"
#include "NavigationData.h"
#include "NavigationSystem.h"

DECLARE_CYCLE_STAT(TEXT("BT Calculate Search Path"), STAT_TacticalAI_CalcSearchPath, STATGROUP_TacticalAI);

UBTTask_CalculateSearchPath::UBTTask_CalculateSearchPath()
{
	NodeName = TEXT("Calculate Search Path");
	bNotifyTick = false;

	// Inherited `BlackboardKey` writes the output `SearchLocation` vector
	BlackboardKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_CalculateSearchPath, BlackboardKey));
	LastKnownLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_CalculateSearchPath, LastKnownLocationKey));
}

EBTNodeResult::Type UBTTask_CalculateSearchPath::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	SCOPE_CYCLE_COUNTER(STAT_TacticalAI_CalcSearchPath);
	TRACE_CPUPROFILER_EVENT_SCOPE(UBTTask_CalculateSearchPath::ExecuteTask);

	AAIController* AIOwner = OwnerComp.GetAIOwner();
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());

	if (!AIOwner || !BB || !NavSys)
	{
		return EBTNodeResult::Failed;
	}

	APawn* ControlledPawn = AIOwner->GetPawn();
	if (!ControlledPawn)
	{
		return EBTNodeResult::Failed;
	}

	// 1. Pull decoupled target data from UTacticalMemoryComponent (or fallback Blackboard key)
	UTacticalMemoryComponent* MemoryComp = AIOwner->FindComponentByClass<UTacticalMemoryComponent>();
	FVector RawOrigin = FVector::ZeroVector;
	FVector EscapeDir = FVector::ZeroVector;

	if (MemoryComp && MemoryComp->GetMemorySnapshot().bHasValidMemory)
	{
		const FTacticalMemorySnapshot& Snap = MemoryComp->GetMemorySnapshot();
		RawOrigin = Snap.LastKnownLocation;
		EscapeDir = Snap.LastKnownVelocity.GetSafeNormal2D();
	}
	else if (LastKnownLocationKey.IsSet())
	{
		RawOrigin = BB->GetValueAsVector(LastKnownLocationKey.SelectedKeyName);
	}
	else
	{
		return EBTNodeResult::Failed;
	}

	// 2. Edge Case Fix: Project mid-air jump / off-ledge coordinate down onto valid NavMesh
	FNavLocation ProjectedOrigin;
	if (!NavSys->ProjectPointToNavigation(RawOrigin, ProjectedOrigin, AirborneProjectionExtent))
	{
		ProjectedOrigin.Location = ControlledPawn->GetActorLocation();
	}

	const ANavigationData* NavData = NavSys->GetDefaultNavDataInstance(FNavigationSystem::DontCreate);
	const FVector PawnLoc = ControlledPawn->GetActorLocation();

	FVector BestLocation = ProjectedOrigin.Location;
	float BestScore = -FLT_MAX;
	bool bFoundValidCandidate = false;

	// 3. Evaluate reachable candidates, rejecting disconnected ledges & recently visited spots
	for (int32 i = 0; i < MaxCandidateSamples; ++i)
	{
		FNavLocation CandidateNav;
		if (!NavSys->GetRandomReachablePointInRadius(ProjectedOrigin.Location, SearchRadius, CandidateNav))
		{
			continue;
		}

		// Verify a complete (non-partial) path exists from the AI pawn's current platform
		if (NavData)
		{
			FPathFindingQuery Query(AIOwner, *NavData, PawnLoc, CandidateNav.Location);
			if (!NavSys->TestPathSync(Query, EPathFindingMode::Regular))
			{
				continue;
			}
		}

		if (MemoryComp && MemoryComp->WasLocationRecentlySearched(CandidateNav.Location))
		{
			continue;
		}

		float Score = FVector::Dist2D(ProjectedOrigin.Location, CandidateNav.Location) * 0.25f;
		if (!EscapeDir.IsNearlyZero())
		{
			const FVector ToCandidate = (CandidateNav.Location - ProjectedOrigin.Location).GetSafeNormal2D();
			Score += FVector::DotProduct(EscapeDir, ToCandidate) * 150.0f;
		}

		if (Score > BestScore)
		{
			BestScore = Score;
			BestLocation = CandidateNav.Location;
			bFoundValidCandidate = true;
		}
	}

	// 4. Graceful fallback on narrow platforms: use projected origin if all samples were filtered out
	if (!bFoundValidCandidate && NavData)
	{
		FPathFindingQuery FallbackQuery(AIOwner, *NavData, PawnLoc, ProjectedOrigin.Location);
		if (!NavSys->TestPathSync(FallbackQuery, EPathFindingMode::Regular))
		{
			BestLocation = PawnLoc;
		}
	}

	if (MemoryComp)
	{
		MemoryComp->RegisterSearchedLocation(BestLocation);
	}

	BB->SetValueAsVector(GetSelectedBlackboardKey(), BestLocation);
	return EBTNodeResult::Succeeded;
}

FString UBTTask_CalculateSearchPath::GetStaticDescription() const
{
	return FString::Printf(
		TEXT("Origin: %s -> Out: %s (R=%.0f, Samples=%d)"),
		*LastKnownLocationKey.SelectedKeyName.ToString(),
		*BlackboardKey.SelectedKeyName.ToString(),
		SearchRadius,
		MaxCandidateSamples
	);
}