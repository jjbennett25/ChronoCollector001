#include "TacticalMemoryComponent.h"
#include "TacticalAIStats.h"
#include "Engine/World.h"

DECLARE_CYCLE_STAT(TEXT("Memory State Update"), STAT_TacticalAI_MemoryUpdate, STATGROUP_TacticalAI);
DECLARE_CYCLE_STAT(TEXT("Memory History Filter"), STAT_TacticalAI_MemoryFilter, STATGROUP_TacticalAI);

UTacticalMemoryComponent::UTacticalMemoryComponent()
{
	// Zero Event Tick: memory state transitions strictly via perception delegates & expiration timer
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UTacticalMemoryComponent::RecordTargetSensed(AActor* TargetActor)
{
	SCOPE_CYCLE_COUNTER(STAT_TacticalAI_MemoryUpdate);
	TRACE_CPUPROFILER_EVENT_SCOPE(UTacticalMemoryComponent::RecordTargetSensed);

	if (!TargetActor)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MemoryRetentionTimerHandle);
	}

	VisitedSearchPoints.Reset();

	CurrentSnapshot.PerceivedTarget = TargetActor;
	CurrentSnapshot.LastKnownLocation = TargetActor->GetActorLocation();
	CurrentSnapshot.LastKnownVelocity = TargetActor->GetVelocity();
	CurrentSnapshot.bHasLineOfSight = true;
	CurrentSnapshot.bHasValidMemory = true;

	OnMemoryUpdated.Broadcast(CurrentSnapshot);
}

void UTacticalMemoryComponent::RecordTargetLost(AActor* TargetActor, const FVector& StimulusLocation, float RetentionSeconds)
{
	SCOPE_CYCLE_COUNTER(STAT_TacticalAI_MemoryUpdate);
	TRACE_CPUPROFILER_EVENT_SCOPE(UTacticalMemoryComponent::RecordTargetLost);

	CurrentSnapshot.PerceivedTarget = nullptr;
	CurrentSnapshot.LastKnownLocation = TargetActor ? TargetActor->GetActorLocation() : StimulusLocation;
	CurrentSnapshot.LastKnownVelocity = TargetActor ? TargetActor->GetVelocity() : FVector::ZeroVector;
	CurrentSnapshot.bHasLineOfSight = false;
	CurrentSnapshot.bHasValidMemory = true;

	if (UWorld* World = GetWorld())
	{
		if (RetentionSeconds > 0.0f)
		{
			World->GetTimerManager().SetTimer(
				MemoryRetentionTimerHandle,
				this,
				&UTacticalMemoryComponent::ClearExpiredMemory,
				RetentionSeconds,
				false
			);
		}
		else
		{
			ClearExpiredMemory();
			return;
		}
	}

	OnMemoryUpdated.Broadcast(CurrentSnapshot);
}

void UTacticalMemoryComponent::ClearExpiredMemory()
{
	SCOPE_CYCLE_COUNTER(STAT_TacticalAI_MemoryUpdate);
	TRACE_CPUPROFILER_EVENT_SCOPE(UTacticalMemoryComponent::ClearExpiredMemory);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MemoryRetentionTimerHandle);
	}

	VisitedSearchPoints.Reset();
	CurrentSnapshot = FTacticalMemorySnapshot();

	OnMemoryUpdated.Broadcast(CurrentSnapshot);
}

bool UTacticalMemoryComponent::WasLocationRecentlySearched(const FVector& CandidatePoint) const
{
	SCOPE_CYCLE_COUNTER(STAT_TacticalAI_MemoryFilter);

	const float MinDistSq = FMath::Square(MinSearchPointSeparation);
	for (const FVector& PrevPoint : VisitedSearchPoints)
	{
		if (FVector::DistSquared(PrevPoint, CandidatePoint) < MinDistSq)
		{
			return true;
		}
	}
	return false;
}

void UTacticalMemoryComponent::RegisterSearchedLocation(const FVector& ChosenPoint)
{
	if (VisitedSearchPoints.Num() >= MaxVisitedSearchHistory)
	{
		VisitedSearchPoints.RemoveAt(0);
	}
	VisitedSearchPoints.Add(ChosenPoint);
}