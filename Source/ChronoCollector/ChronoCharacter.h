// Source/ChronoCollector/ChronoCharacter.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "ChronoCharacter.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class CHRONOCOLLECTOR_API AChronoCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AChronoCharacter();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;
	virtual bool CanJumpInternal_Implementation() const override;

public:
	virtual void Jump() override;
	virtual void StopJumping() override;
	virtual void OnJumped_Implementation() override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	virtual void FellOutOfWorld(const class UDamageType& dmgType) override;

	UFUNCTION(BlueprintCallable, Category = "Chrono|Movement")
	void MoveHorizontal(float AxisValue);

	UFUNCTION(BlueprintCallable, Category = "Chrono|Movement")
	void ApplyMovementTuning();

	UFUNCTION(BlueprintCallable, Category = "Chrono|Movement")
	void SnapToMovementPlane();

	UFUNCTION(BlueprintCallable, Category = "Chrono|Boundaries")
	void SetSafeRespawnTransform(const FTransform& NewRespawnTransform);

	UFUNCTION(BlueprintCallable, Category = "Chrono|Boundaries")
	void RespawnAtSafePoint();

	UFUNCTION(BlueprintCallable, Category = "Chrono|Boundaries")
	bool TryRegisterCheckpoint(int32 CheckpointOrder, const FTransform& NewRespawnTransform, bool bAllowBacktrack = true);

	UFUNCTION(BlueprintPure, Category = "Chrono|Boundaries")
	FTransform GetSafeRespawnTransform() const { return SafeRespawnTransform; }

	UFUNCTION(BlueprintCallable, Category = "Chrono|WeaponRig")
	void RefreshWeaponSocketAttachment();

	// --- Hand-Socketed Rifle Components (Attached to GetMesh() -> "RifleGripSocket" on hand_r) ---

	/** Snaps to RifleGripSocket on hand_r with AbsoluteScale=true so 0.01 FBX bone scale never shrinks rifle. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|WeaponRig")
	TObjectPtr<USceneComponent> RifleSwayPivot;

	/** Assign steampunk_rifle StaticMesh here in BP_PlayerChar. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|WeaponRig")
	TObjectPtr<UStaticMeshComponent> RifleMesh;

	/** Muzzle socket at the rifle barrel tip. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|WeaponRig")
	TObjectPtr<USceneComponent> RifleMuzzlePoint;

	// --- Character & Rifle Socket Alignment (Live Editable in BP_PlayerChar Viewport) ---

	/** Socket name created on bone 'hand_r' inside SteampunkChar_Skeleton. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	FName RifleAttachSocketName = TEXT("RifleGripSocket");

	/** Places boots of 175 cm Meshy character flush on the bottom of the 88 cm half-height capsule. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	FVector CharacterMeshLocation = FVector(0.0f, 0.0f, -88.0f);

	/** Base Yaw so character faces +X when moving right (-90 for standard UE/Meshy Y-forward import). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	float CharacterBaseYaw = -90.0f;

	/** Fine-tune rotation of the rifle relative to hand_r's RifleGripSocket. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	FRotator RifleSocketRotationOffset = FRotator(0.0f, 0.0f, 0.0f);

	/** Shifts rifle so its pistol grip sits dead-center on RifleGripSocket (0,0,0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	FVector RifleGripMeshOffset = FVector(27.4f, 0.0f, 11.1f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	FRotator RifleMeshRotation = FRotator(0.0f, 180.0f, 0.0f);

	/** World-space scale of steampunk_rifle (0.38 turns 190 cm sculpt into realistic ~72 cm rifle). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	FVector RifleMeshScale = FVector(0.38f, 0.38f, 0.38f);

	/** Organic secondary pitch lag on the rifle during jumps, falls, and landings. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|WeaponRig")
	float RifleAirLagPitchDeg = 12.0f;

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
	void StartApexGravityTimer();
	void ApplyFallGravity();
	void ExpireCoyoteTime();
	void ExpireJumpBuffer();

	void WakeVisualMotionTimer();
	void UpdateVisualRigMotion();

	FTransform SafeRespawnTransform;
	int32 ActiveCheckpointOrder = -1;

	FTimerHandle CoyoteTimerHandle;
	FTimerHandle JumpBufferTimerHandle;
	FTimerHandle ApexGravityTimerHandle;
	FTimerHandle VisualMotionTimerHandle;

	float TargetFacingOffsetYaw = 0.0f;
	float CurrentFacingOffsetYaw = 0.0f;
	FRotator CurrentRifleDynRot = FRotator::ZeroRotator;
	float LandingSquashAlpha = 0.0f;

	bool bCoyoteTimeActive = false;
	bool bJumpBuffered = false;
	bool bConsumedGroundJump = false;

	static constexpr float VisualMotionInterval = 0.016f;
};