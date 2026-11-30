#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTTask_CalculateSearchPath.generated.h"

UCLASS()
class CHRONOCOLLECTOR_API UBTTask_CalculateSearchPath : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTTask_CalculateSearchPath();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;

	/** Fallback Blackboard key if UTacticalMemoryComponent is not attached (decoupled fallback). */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector LastKnownLocationKey;

	/** Search radius around projected LastKnownLocation (cm). */
	UPROPERTY(EditAnywhere, Category = "TacticalAI|Search", meta = (ClampMin = "50.0"))
	float SearchRadius = 350.0f;

	/** Number of candidate NavMesh samples evaluated per execution to avoid ledges & visited spots. */
	UPROPERTY(EditAnywhere, Category = "TacticalAI|Search", meta = (ClampMin = "1", ClampMax = "16"))
	int32 MaxCandidateSamples = 8;

	/** Projection box used when target broke line-of-sight while airborne above the NavMesh. */
	UPROPERTY(EditAnywhere, Category = "TacticalAI|Search")
	FVector AirborneProjectionExtent = FVector(300.0f, 300.0f, 650.0f);
};