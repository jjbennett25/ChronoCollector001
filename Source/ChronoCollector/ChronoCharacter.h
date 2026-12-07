#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "ChronoCharacter.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UNiagaraSystem;

UCLASS()
class CHRONOCOLLECTOR_API AChronoCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AChronoCharacter();

protected:
	virtual void BeginPlay() override;
	virtual bool CanJumpInternal_Implementation() const override;

public:
	// Intercepts all Blueprint & C++ movement input so FacingSignX (+1 Right / -1 Left) & Right-Click Aim always work
	virtual void AddMovementInput(FVector WorldDirection, float ScaleValue = 1.0f, bool bForce = false) override;
	virtual void Jump() override;
	virtual void StopJumping() override;
	virtual void OnJumped_Implementation() override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	virtual void FellOutOfWorld(const class UDamageType& dmgType) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category = "Chrono|Movement")
	void MoveHorizontal(float AxisValue);

	UFUNCTION(BlueprintCallable, Category = "Chrono|Movement")
	void ApplyMovementTuning();

	UFUNCTION(BlueprintCallable, Category = "Chrono|Movement")
	void SnapToMovementPlane();

	/** Called by ChronoProceduralCourse so no PlayerStart is needed and camera stays locked to 2.5D side-scroller. */
	UFUNCTION(BlueprintCallable, Category = "Chrono|Movement")
	void TeleportToProceduralStart(const FVector& StartLocation, float InTrackY);

	UFUNCTION(BlueprintCallable, Category = "Chrono|WeaponRig")
	void StartAiming();

	UFUNCTION(BlueprintCallable, Category = "Chrono|WeaponRig")
	void StopAiming();

	UFUNCTION(BlueprintCallable, Category = "Chrono|WeaponRig")
	void FirePaintball();

	UFUNCTION(BlueprintCallable, Category = "Chrono|Boundaries")
	void SetSafeRespawnTransform(const FTransform& NewRespawnTransform);

	UFUNCTION(BlueprintCallable, Category = "Chrono|Boundaries")
	void RespawnAtSafePoint();

	UFUNCTION(BlueprintCallable, Category = "Chrono|Boundaries")
	bool TryRegisterCheckpoint(int32 CheckpointOrder, const FTransform& NewRespawnTransform, bool bAllowBacktrack = true);

	UFUNCTION(BlueprintPure, Category = "Chrono|Boundaries")
	FTransform GetSafeRespawnTransform() const { return SafeRespawnTransform; }

	// --- Hand-Socketed Level Rifle Components ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|WeaponRig")
	TObjectPtr<USceneComponent> RifleSwayPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|WeaponRig")
	TObjectPtr<UStaticMeshComponent> RifleMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|WeaponRig")
	TObjectPtr<USceneComponent> RifleMuzzlePoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	FName RifleAttachSocketName = TEXT("RifleGripSocket");

	/** Hold Right-Click to plant feet in place and aim Left/Right with A/D. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	bool bStopMovementWhileAiming = true;

	UPROPERTY(BlueprintReadOnly, Category = "Chrono|WeaponRig")
	bool bIsAiming = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	float RifleAirLagPitchDeg = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	TArray<FLinearColor> PaintballPalette;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	TObjectPtr<UNiagaraSystem> MuzzleFlashVFX;

	// --- 2.5D Plane & Movement Parameters ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|PlaneConstraint")
	bool bAutoLockSpawnPlaneY = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|PlaneConstraint")
	float LockedPlaneY = -200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement")
	bool bApplyTunedMovementOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "100.0"))
	float TunedMaxWalkSpeed = 750.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "100.0"))
	float TunedJumpZVelocity = 980.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "0.5"))
	float BaseGravityScale = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "1.0"))
	float FallGravityMultiplier = 1.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float VariableJumpCutMultiplier = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TunedAirControl = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "0.0"))
	float TunedGroundFriction = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "0.0"))
	float TunedBrakingDecelerationWalking = 2400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "100.0"))
	float TunedMaxAcceleration = 2800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Movement", meta = (ClampMin = "1", ClampMax = "3"))
	int32 TunedJumpMaxCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|JumpFeel", meta = (ClampMin = "0.0", ClampMax = "0.4"))
	float CoyoteTimeDuration = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|JumpFeel", meta = (ClampMin = "0.0", ClampMax = "0.4"))
	float JumpBufferDuration = 0.12f;

private:
	void AttachPivotToHandBone();
	void StartApexGravityTimer();
	void ApplyFallGravity();
	void ExpireCoyoteTime();
	void ExpireJumpBuffer();

	void WakeVisualMotionTimer();
	void UpdateVisualRigMotion();

	FTransform SafeRespawnTransform;
	int32 ActiveCheckpointOrder = -1;
	int32 NextPaletteIndex = 0;

	FTimerHandle CoyoteTimerHandle;
	FTimerHandle JumpBufferTimerHandle;
	FTimerHandle ApexGravityTimerHandle;
	FTimerHandle VisualMotionTimerHandle;

	float BaseMeshYaw = -90.0f;
	float FacingSignX = 1.0f; // +1.0 = Right (+X), -1.0 = Left (-X)
	float TargetFacingOffsetYaw = 0.0f;
	float CurrentFacingOffsetYaw = 0.0f;
	float CurrentRifleDynPitch = 0.0f;
	float LandingSquashAlpha = 0.0f;

	bool bCoyoteTimeActive = false;
	bool bJumpBuffered = false;
	bool bConsumedGroundJump = false;

	static constexpr float VisualMotionInterval = 0.016f;
};