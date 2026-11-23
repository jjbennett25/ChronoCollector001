#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "ChronoBoundaryManager.generated.h"

class UBoxComponent;
class USoundBase;

UCLASS()
class CHRONOCOLLECTOR_API AChronoBoundaryManager : public AActor
{
	GENERATED_BODY()

public:
	AChronoBoundaryManager();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<USceneComponent> BoundsRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UBoxComponent> LeftWall;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UBoxComponent> RightWall;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UBoxComponent> CeilingWall;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UBoxComponent> KillZoneTrigger;

	// Pre-tuned to FinalPrototypeLevel's exact geometry span; also callable from AProceduralLevelGenerator
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Bounds")
	float MinX = -4050.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Bounds")
	float MaxX = 4050.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Bounds")
	float KillZ = -650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Bounds")
	float MaxZ = 4150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Bounds")
	float TrackY = -200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Bounds")
	float DepthHalfExtentY = 1200.0f;

	/** Damage dealt via ApplyDamage when falling into KillZ (0.0 = penalty-free checkpoint reset). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Recovery", meta = (ClampMin = "0.0"))
	float FallDamagePenalty = 25.0f;

	/** Destroys stray non-player pawns (e.g., wandering enemies) that fall into the abyss. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Recovery")
	bool bCleanupFallenEnemies = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Recovery")
	TObjectPtr<USoundBase> FallRecoverySound;

	/** Dynamically resizes all boundary walls and Kill-Z trigger (used in editor & procedural levels). */
	UFUNCTION(BlueprintCallable, Category = "Chrono|Bounds")
	void ConfigureBounds(float InMinX, float InMaxX, float InKillZ, float InMaxZ, float InTrackY);

private:
	void RebuildBoundaryBoxes();
	void ClearRecoveryCooldown();

	UFUNCTION()
	void OnKillZoneOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	FTimerHandle RecoveryCooldownTimer;
	bool bRecoveryOnCooldown = false;
};