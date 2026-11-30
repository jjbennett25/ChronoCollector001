#include "TacticalAIController.h"
#include "TacticalAIStats.h"
#include "ChronoCharacter.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"

DECLARE_CYCLE_STAT(TEXT("Perception Stimulus Handler"), STAT_TacticalAI_PerceptionUpdate, STATGROUP_TacticalAI);

ATacticalAIController::ATacticalAIController()
{
	// No custom Tick logic: perception & memory run strictly on event delegates
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	TacticalPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("TacticalPerception"));
	SetPerceptionComponent(*TacticalPerception);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 1300.0f;
	SightConfig->LoseSightRadius = 1600.0f;
	SightConfig->PeripheralVisionAngleDegrees = 85.0f;
	SightConfig->SetMaxAge(SightMaxAgeSeconds);
	SightConfig->AutoSuccessRangeFromLastSeenLocation = -1.0f;
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	TacticalPerception->ConfigureSense(*SightConfig);
	TacticalPerception->SetDominantSense(SightConfig->GetSenseImplementation());

	TacticalMemory = CreateDefaultSubobject<UTacticalMemoryComponent>(TEXT("TacticalMemory"));
}

void ATacticalAIController::BeginPlay()
{
	Super::BeginPlay();

	if (TacticalPerception)
	{
		TacticalPerception->OnTargetPerceptionUpdated.AddDynamic(this, &ATacticalAIController::OnTargetDetected);
		TacticalPerception->OnTargetPerceptionForgotten.AddDynamic(this, &ATacticalAIController::OnTargetForgotten);
	}

	if (TacticalMemory)
	{
		TacticalMemory->OnMemoryUpdated.AddDynamic(this, &ATacticalAIController::SyncBlackboardFromMemory);
	}
}

void ATacticalAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (bConstrainPawnTo25DPlane)
	{
		if (ACharacter* EnemyChar = Cast<ACharacter>(InPawn))
		{
			if (UCharacterMovementComponent* MoveComp = EnemyChar->GetCharacterMovement())
			{
				const float SpawnY = EnemyChar->GetActorLocation().Y;
				MoveComp->bConstrainToPlane = true;
				MoveComp->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
				MoveComp->SetPlaneConstraintOrigin(FVector(0.0f, SpawnY, 0.0f));
				MoveComp->bSnapToPlaneAtStart = true;
			}
		}
	}

	if (BehaviorTreeAsset)
	{
		RunBehaviorTree(BehaviorTreeAsset);
	}
}

void ATacticalAIController::OnTargetDetected(AActor* Actor, FAIStimulus Stimulus)
{
	SCOPE_CYCLE_COUNTER(STAT_TacticalAI_PerceptionUpdate);
	TRACE_CPUPROFILER_EVENT_SCOPE(ATacticalAIController::OnTargetDetected);

	if (!Actor || !TacticalMemory)
	{
		return;
	}

	// Only react to the player pawn (ignore other AI grunts, bosses, or turrets)
	const bool bIsPlayer = Actor->IsA<AChronoCharacter>() || (Actor == UGameplayStatics::GetPlayerPawn(this, 0));
	if (!bIsPlayer)
	{
		return;
	}

	if (Stimulus.WasSuccessfullySensed())
	{
		TacticalMemory->RecordTargetSensed(Actor);
	}
	else
	{
		const float RetentionTime = SightConfig ? SightConfig->GetMaxAge() : SightMaxAgeSeconds;
		TacticalMemory->RecordTargetLost(Actor, Stimulus.StimulusLocation, RetentionTime);
	}
}

void ATacticalAIController::OnTargetForgotten(AActor* Actor)
{
	SCOPE_CYCLE_COUNTER(STAT_TacticalAI_PerceptionUpdate);

	if (TacticalMemory)
	{
		TacticalMemory->ClearExpiredMemory();
	}
}

void ATacticalAIController::SyncBlackboardFromMemory(const FTacticalMemorySnapshot& Snapshot)
{
	UBlackboardComponent* BB = GetBlackboardComponent();
	if (!BB)
	{
		return;
	}

	if (Snapshot.bHasLineOfSight && Snapshot.PerceivedTarget.IsValid())
	{
		BB->SetValueAsObject(TargetActorKeyName, Snapshot.PerceivedTarget.Get());
		BB->SetValueAsVector(LastKnownLocationKeyName, Snapshot.LastKnownLocation);
	}
	else if (Snapshot.bHasValidMemory)
	{
		BB->ClearValue(TargetActorKeyName);
		BB->SetValueAsVector(LastKnownLocationKeyName, Snapshot.LastKnownLocation);
	}
	else
	{
		// Memory MaxAge expired -> clear all tactical keys cleanly so Investigate exits
		BB->ClearValue(TargetActorKeyName);
		BB->ClearValue(LastKnownLocationKeyName);
		BB->ClearValue(SearchLocationKeyName);
	}
}