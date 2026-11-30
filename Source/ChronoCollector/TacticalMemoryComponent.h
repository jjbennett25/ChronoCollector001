#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "TacticalMemoryComponent.generated.h"

USTRUCT(BlueprintType)
struct FTacticalMemorySnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "TacticalAI|Memory")
	TWeakObjectPtr<AActor> PerceivedTarget = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "TacticalAI|Memory")
	FVector LastKnownLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "TacticalAI|Memory")
	FVector LastKnownVelocity = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "TacticalAI|Memory")
	bool bHasLineOfSight = false;

	UPROPERTY(BlueprintReadOnly, Category = "TacticalAI|Memory")
	bool bHasValidMemory = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTacticalMemoryUpdated, const FTacticalMemorySnapshot&, Snapshot);

UCLASS(ClassGroup = (AI), meta = (BlueprintSpawnableComponent))
class CHRONOCOLLECTOR_API UTacticalMemoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTacticalMemoryComponent();

	/** Event-driven broadcast whenever target sight is acquired, lost, or expired. */
	UPROPERTY(BlueprintAssignable, Category = "TacticalAI|Memory")
	FOnTacticalMemoryUpdated OnMemoryUpdated;

	/** Minimum distance (cm) between consecutive search points to prevent redundant backtracking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TacticalAI|Memory", meta = (ClampMin = "25.0"))
	float MinSearchPointSeparation = 140.0f;

	/** Max number of recent search coordinates remembered per investigation loop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TacticalAI|Memory", meta = (ClampMin = "1", ClampMax = "12"))
	int32 MaxVisitedSearchHistory = 4;

	void RecordTargetSensed(AActor* TargetActor);
	void RecordTargetLost(AActor* TargetActor, const FVector& StimulusLocation, float RetentionSeconds);
	void ClearExpiredMemory();

	UFUNCTION(BlueprintPure, Category = "TacticalAI|Memory")
	const FTacticalMemorySnapshot& GetMemorySnapshot() const { return CurrentSnapshot; }

	bool WasLocationRecentlySearched(const FVector& CandidatePoint) const;
	void RegisterSearchedLocation(const FVector& ChosenPoint);

private:
	FTacticalMemorySnapshot CurrentSnapshot;
	TArray<FVector> VisitedSearchPoints;
	FTimerHandle MemoryRetentionTimerHandle;
};