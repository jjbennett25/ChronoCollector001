// Source/ChronoCollector/ChronoCheckpoint.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "ChronoCheckpoint.generated.h"

class UBoxComponent;
class UPointLightComponent;
class USoundBase;
class AChronoCharacter;

UCLASS()
class CHRONOCOLLECTOR_API AChronoCheckpoint : public AActor
{
	GENERATED_BODY()

public:
	AChronoCheckpoint();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<USceneComponent> CheckpointRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UBoxComponent> CheckpointTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<USceneComponent> RespawnAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UPointLightComponent> BeaconLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Checkpoint")
	int32 CheckpointOrder = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Checkpoint")
	bool bAllowBacktrackActivation = true;

	/** Draggable 3D diamond gizmo in viewport! Offsets trigger & respawn out into the player's path
	    so BP_Gramophone can sit safely back/beside the platform without blocking movement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Checkpoint", meta = (MakeEditWidget = true))
	FVector TriggerLaneOffset = FVector(0.0f, 200.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Checkpoint")
	FVector TriggerBoxExtent = FVector(95.0f, 130.0f, 140.0f);

	/** Ensures decorative Gramophone meshes never snag or block the character capsule. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Checkpoint")
	bool bDisablePropMeshCollision = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Checkpoint")
	TObjectPtr<USoundBase> ActivationSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Visuals")
	FLinearColor StandbyLightColor = FLinearColor(1.0f, 0.42f, 0.12f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Visuals")
	FLinearColor ActiveLightColor = FLinearColor(1.0f, 0.82f, 0.28f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Visuals")
	float StandbyIntensity = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Visuals")
	float ActiveIntensity = 3800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|GramophoneAnimation")
	FRotator PlatterSpinSpeed = FRotator(0.0f, 120.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|GramophoneAnimation")
	FRotator CrankSpinSpeed = FRotator(120.0f, 0.0f, 0.0f);

	UFUNCTION(BlueprintImplementableEvent, Category = "Chrono|Checkpoint")
	void OnCheckpointActivatedBP(AChronoCharacter* Activator);

	UFUNCTION(BlueprintPure, Category = "Chrono|Checkpoint")
	bool IsCheckpointActivated() const { return bIsActivated; }

private:
	void RefreshTriggerPlacement();
	void UpdateGramophoneSpin();

	UFUNCTION()
	void OnTriggerOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	TWeakObjectPtr<USceneComponent> CachedPlatterPivot;
	TWeakObjectPtr<USceneComponent> CachedCrankPivot;
	FTimerHandle SpinTimerHandle;
	bool bIsActivated = false;

	static constexpr float SpinTimerInterval = 0.033f;
};