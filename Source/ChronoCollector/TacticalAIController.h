#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "TacticalMemoryComponent.h"
#include "TacticalAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UBehaviorTree;

UCLASS()
class CHRONOCOLLECTOR_API ATacticalAIController : public AAIController
{
	GENERATED_BODY()

public:
	ATacticalAIController();

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TacticalAI|Components")
	TObjectPtr<UAIPerceptionComponent> TacticalPerception;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TacticalAI|Components")
	TObjectPtr<UTacticalMemoryComponent> TacticalMemory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TacticalAI|Perception")
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	/** Behavior Tree automatically started when this controller possesses an enemy pawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TacticalAI|Behavior")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	/** Locks possessed ACharacter onto its initial spawn Y plane so it stays aligned with the 2.5D track. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TacticalAI|SideScroller")
	bool bConstrainPawnTo25DPlane = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TacticalAI|BlackboardKeys")
	FName TargetActorKeyName = TEXT("TargetActor");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TacticalAI|BlackboardKeys")
	FName LastKnownLocationKeyName = TEXT("LastKnownLocation");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TacticalAI|BlackboardKeys")
	FName SearchLocationKeyName = TEXT("SearchLocation");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TacticalAI|Perception", meta = (ClampMin = "1.0"))
	float SightMaxAgeSeconds = 5.0f;

private:
	UFUNCTION()
	void OnTargetDetected(AActor* Actor, FAIStimulus Stimulus);

	UFUNCTION()
	void OnTargetForgotten(AActor* Actor);

	UFUNCTION()
	void SyncBlackboardFromMemory(const FTacticalMemorySnapshot& Snapshot);
};