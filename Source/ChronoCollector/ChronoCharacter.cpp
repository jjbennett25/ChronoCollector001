// Source/ChronoCollector/ChronoCharacter.cpp
#include "ChronoCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Engine/World.h"

AChronoCharacter::AChronoCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	if (USkeletalMeshComponent* CharMesh = GetMesh())
	{
		CharMesh->SetRelativeLocation(CharacterMeshLocation);
		CharMesh->SetRelativeRotation(FRotator(0.0f, CharacterBaseYaw, 0.0f));
		CharMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	}

	RifleSwayPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RifleSwayPivot"));
	RifleSwayPivot->SetupAttachment(GetMesh(), RifleAttachSocketName);
	RifleSwayPivot->SetUsingAbsoluteScale(true);

	RifleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RifleMesh"));
	RifleMesh->SetupAttachment(RifleSwayPivot);
	RifleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RifleMesh->SetGenerateOverlapEvents(false);

	RifleMuzzlePoint = CreateDefaultSubobject<USceneComponent>(TEXT("RifleMuzzlePoint"));
	RifleMuzzlePoint->SetupAttachment(RifleMesh);
	RifleMuzzlePoint->SetRelativeLocation(FVector(-92.0f, 0.0f, -8.5f));
	RifleMuzzlePoint->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));

	RefreshWeaponSocketAttachment();
	ApplyMovementTuning();
}

void AChronoCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshWeaponSocketAttachment();
}

void AChronoCharacter::RefreshWeaponSocketAttachment()
{
	if (USkeletalMeshComponent* CharMesh = GetMesh())
	{
		CharMesh->SetRelativeLocation(CharacterMeshLocation);
		CharMesh->SetRelativeRotation(FRotator(0.0f, CharacterBaseYaw + TargetFacingOffsetYaw, 0.0f));

		if (RifleSwayPivot)
		{
			RifleSwayPivot->SetUsingAbsoluteScale(true);
			RifleSwayPivot->AttachToComponent(
				CharMesh,
				FAttachmentTransformRules::SnapToTargetNotIncludingScale,
				RifleAttachSocketName
			);
			RifleSwayPivot->SetRelativeLocation(FVector::ZeroVector);
			RifleSwayPivot->SetRelativeRotation(RifleSocketRotationOffset);
			RifleSwayPivot->SetWorldScale3D(FVector::OneVector);
		}
	}

	if (RifleMesh)
	{
		RifleMesh->SetRelativeLocation(RifleGripMeshOffset);
		RifleMesh->SetRelativeRotation(RifleMeshRotation);
		RifleMesh->SetRelativeScale3D(RifleMeshScale);
	}
}

void AChronoCharacter::BeginPlay()
{
	if (bAutoLockSpawnPlaneY)
	{
		LockedPlaneY = GetActorLocation().Y;
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->SetPlaneConstraintOrigin(FVector(0.0f, LockedPlaneY, 0.0f));
		}
	}

	Super::BeginPlay();

	if (bApplyTunedMovementOnBeginPlay)
	{
		ApplyMovementTuning();
	}

	RefreshWeaponSocketAttachment();

	// Hide old sphere placeholder (PlayerCharFiller) once SkeletalMesh is assigned
	if (GetMesh() && GetMesh()->GetSkeletalMeshAsset() != nullptr)
	{
		TArray<UStaticMeshComponent*> StaticComps;
		GetComponents<UStaticMeshComponent>(StaticComps);
		for (UStaticMeshComponent* Comp : StaticComps)
		{
			if (Comp && Comp != RifleMesh && Comp->GetName().Contains(TEXT("PlayerCharFiller")))
			{
				Comp->SetHiddenInGame(true);
				Comp->SetVisibility(false);
				Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}
	}

	SnapToMovementPlane();

	SafeRespawnTransform = GetActorTransform();
	FVector SafeLoc = SafeRespawnTransform.GetLocation();
	SafeLoc.Y = LockedPlaneY;
	SafeRespawnTransform.SetLocation(SafeLoc);
}

void AChronoCharacter::ApplyMovementTuning()
{
	JumpMaxHoldTime = 0.0f;
	JumpMaxCount = TunedJumpMaxCount;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	MoveComp->bConstrainToPlane = true;
	MoveComp->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
	MoveComp->SetPlaneConstraintOrigin(FVector(0.0f, LockedPlaneY, 0.0f));
	MoveComp->bSnapToPlaneAtStart = true;
	MoveComp->bOrientRotationToMovement = false;

	MoveComp->MaxWalkSpeed = TunedMaxWalkSpeed;
	MoveComp->JumpZVelocity = TunedJumpZVelocity;
	MoveComp->GravityScale = BaseGravityScale;
	MoveComp->AirControl = TunedAirControl;
	MoveComp->AirControlBoostMultiplier = 2.0f;
	MoveComp->GroundFriction = TunedGroundFriction;
	MoveComp->BrakingDecelerationWalking = TunedBrakingDecelerationWalking;
	MoveComp->BrakingDecelerationFalling = 200.0f;
	MoveComp->MaxAcceleration = TunedMaxAcceleration;
	MoveComp->PerchRadiusThreshold = 15.0f;
}

void AChronoCharacter::SnapToMovementPlane()
{
	FVector Loc = GetActorLocation();
	if (!FMath::IsNearlyEqual(Loc.Y, LockedPlaneY, 0.01f))
	{
		Loc.Y = LockedPlaneY;
		SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void AChronoCharacter::MoveHorizontal(float AxisValue)
{
	if (Controller && !FMath::IsNearlyZero(AxisValue))
	{
		AddMovementInput(FVector(1.0f, 0.0f, 0.0f), AxisValue);
		TargetFacingOffsetYaw = (AxisValue > 0.0f) ? 0.0f : 180.0f;
		WakeVisualMotionTimer();
	}
}

void AChronoCharacter::WakeVisualMotionTimer()
{
	UWorld* World = GetWorld();
	if (World && !World->GetTimerManager().IsTimerActive(VisualMotionTimerHandle))
	{
		World->GetTimerManager().SetTimer(
			VisualMotionTimerHandle,
			this,
			&AChronoCharacter::UpdateVisualRigMotion,
			VisualMotionInterval,
			true
		);
	}
}

void AChronoCharacter::UpdateVisualRigMotion()
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	USkeletalMeshComponent* CharMesh = GetMesh();
	if (!MoveComp || !CharMesh || !RifleSwayPivot)
	{
		return;
	}

	const float Dt = VisualMotionInterval;
	const FVector Vel = GetVelocity();
	const bool bOnGround = MoveComp->IsMovingOnGround();

	// Smoothly turn SkeletalMesh between +X (0 offset) and -X (180 offset) without rotating Capsule or Camera
	const float YawDelta = FMath::FindDeltaAngleDegrees(CurrentFacingOffsetYaw, TargetFacingOffsetYaw);
	CurrentFacingOffsetYaw = FMath::UnwindDegrees(CurrentFacingOffsetYaw + YawDelta * FMath::Clamp(Dt * 18.0f, 0.0f, 1.0f));
	CharMesh->SetRelativeRotation(FRotator(0.0f, CharacterBaseYaw + CurrentFacingOffsetYaw, 0.0f));

	// Secondary inertia sway on RifleSwayPivot (layers organically onto hand_r's skeletal animation)
	FRotator TargetRifleDynRot = FRotator::ZeroRotator;
	if (!bOnGround)
	{
		const float VelZNorm = FMath::Clamp(Vel.Z / FMath::Max(100.0f, TunedJumpZVelocity), -1.2f, 1.0f);
		TargetRifleDynRot.Pitch = -VelZNorm * RifleAirLagPitchDeg;
	}

	if (LandingSquashAlpha > 0.001f)
	{
		LandingSquashAlpha = FMath::FInterpTo(LandingSquashAlpha, 0.0f, Dt, 12.0f);
		TargetRifleDynRot.Pitch -= 10.0f * LandingSquashAlpha;
	}
	else
	{
		LandingSquashAlpha = 0.0f;
	}

	// Add subtle turn-whip roll when changing directions quickly
	TargetRifleDynRot.Roll = FMath::Clamp(YawDelta * 0.08f, -8.0f, 8.0f);

	CurrentRifleDynRot = FMath::RInterpTo(CurrentRifleDynRot, TargetRifleDynRot, Dt, 14.0f);
	RifleSwayPivot->SetRelativeRotation(RifleSocketRotationOffset + CurrentRifleDynRot);

	const bool bAtRest = bOnGround
		&& FMath::Abs(Vel.X) <= 5.0f
		&& FMath::Abs(YawDelta) < 0.4f
		&& FMath::Abs(CurrentRifleDynRot.Pitch) < 0.2f
		&& FMath::Abs(CurrentRifleDynRot.Roll) < 0.2f
		&& LandingSquashAlpha <= 0.005f;

	if (bAtRest)
	{
		CurrentFacingOffsetYaw = TargetFacingOffsetYaw;
		CurrentRifleDynRot = FRotator::ZeroRotator;
		CharMesh->SetRelativeRotation(FRotator(0.0f, CharacterBaseYaw + TargetFacingOffsetYaw, 0.0f));
		RifleSwayPivot->SetRelativeRotation(RifleSocketRotationOffset);

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(VisualMotionTimerHandle);
		}
	}
}

bool AChronoCharacter::CanJumpInternal_Implementation() const
{
	if (bCoyoteTimeActive)
	{
		return true;
	}
	return Super::CanJumpInternal_Implementation();
}

void AChronoCharacter::Jump()
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	if (bCoyoteTimeActive && MoveComp->IsFalling())
	{
		bCoyoteTimeActive = false;
		bConsumedGroundJump = true;

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(CoyoteTimerHandle);
		}

		MoveComp->GravityScale = BaseGravityScale;
		LaunchCharacter(FVector(0.0f, 0.0f, MoveComp->JumpZVelocity), false, true);
		JumpCurrentCount = 1;
		OnJumped();
		return;
	}

	if (CanJump())
	{
		MoveComp->GravityScale = BaseGravityScale;
		Super::Jump();
		return;
	}

	if (MoveComp->IsFalling() && JumpBufferDuration > 0.0f)
	{
		bJumpBuffered = true;
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				JumpBufferTimerHandle,
				this,
				&AChronoCharacter::ExpireJumpBuffer,
				JumpBufferDuration,
				false
			);
		}
	}
}

void AChronoCharacter::StopJumping()
{
	Super::StopJumping();

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	if (MoveComp->IsFalling() && MoveComp->Velocity.Z > 0.0f)
	{
		MoveComp->Velocity.Z *= VariableJumpCutMultiplier;
		ApplyFallGravity();
	}
}

void AChronoCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();

	bConsumedGroundJump = true;
	bCoyoteTimeActive = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CoyoteTimerHandle);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->GravityScale = BaseGravityScale;
	}

	StartApexGravityTimer();
	WakeVisualMotionTimer();
}

void AChronoCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	if (MoveComp->IsMovingOnGround())
	{
		bCoyoteTimeActive = false;
		bConsumedGroundJump = false;
		MoveComp->GravityScale = BaseGravityScale;

		if (PrevMovementMode == MOVE_Falling)
		{
			LandingSquashAlpha = 1.0f;
			WakeVisualMotionTimer();
		}

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(CoyoteTimerHandle);
			World->GetTimerManager().ClearTimer(ApexGravityTimerHandle);
		}

		SnapToMovementPlane();

		if (bJumpBuffered)
		{
			bJumpBuffered = false;
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().ClearTimer(JumpBufferTimerHandle);
			}
			Jump();
		}
		return;
	}

	if (PrevMovementMode == MOVE_Walking && MoveComp->MovementMode == MOVE_Falling && !bConsumedGroundJump && !bPressedJump)
	{
		WakeVisualMotionTimer();
		if (CoyoteTimeDuration > 0.0f)
		{
			bCoyoteTimeActive = true;
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(
					CoyoteTimerHandle,
					this,
					&AChronoCharacter::ExpireCoyoteTime,
					CoyoteTimeDuration,
					false
				);
			}
		}
		else
		{
			ApplyFallGravity();
		}
	}
}

void AChronoCharacter::StartApexGravityTimer()
{
	UWorld* World = GetWorld();
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!World || !MoveComp)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(ApexGravityTimerHandle);

	const float EffectiveUpGravity = FMath::Abs(MoveComp->GetGravityZ()) * BaseGravityScale;
	if (EffectiveUpGravity > KINDA_SMALL_NUMBER && MoveComp->JumpZVelocity > 0.0f)
	{
		const float TimeToApex = MoveComp->JumpZVelocity / EffectiveUpGravity;
		World->GetTimerManager().SetTimer(
			ApexGravityTimerHandle,
			this,
			&AChronoCharacter::ApplyFallGravity,
			TimeToApex,
			false
		);
	}
}

void AChronoCharacter::ApplyFallGravity()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ApexGravityTimerHandle);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		if (MoveComp->IsFalling())
		{
			MoveComp->GravityScale = BaseGravityScale * FallGravityMultiplier;
		}
	}
}

void AChronoCharacter::ExpireCoyoteTime()
{
	bCoyoteTimeActive = false;
	ApplyFallGravity();
}

void AChronoCharacter::ExpireJumpBuffer()
{
	bJumpBuffered = false;
}

void AChronoCharacter::SetSafeRespawnTransform(const FTransform& NewRespawnTransform)
{
	SafeRespawnTransform = NewRespawnTransform;
	FVector SafeLoc = SafeRespawnTransform.GetLocation();
	SafeLoc.Y = LockedPlaneY;
	SafeRespawnTransform.SetLocation(SafeLoc);
}

void AChronoCharacter::RespawnAtSafePoint()
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->GravityScale = BaseGravityScale;
	}

	SetActorTransform(SafeRespawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	SnapToMovementPlane();
	WakeVisualMotionTimer();
}

void AChronoCharacter::FellOutOfWorld(const UDamageType& dmgType)
{
	RespawnAtSafePoint();
}

bool AChronoCharacter::TryRegisterCheckpoint(int32 CheckpointOrder, const FTransform& NewRespawnTransform, bool bAllowBacktrack)
{
	if (!bAllowBacktrack && CheckpointOrder < ActiveCheckpointOrder)
	{
		return false;
	}

	ActiveCheckpointOrder = CheckpointOrder;
	SetSafeRespawnTransform(NewRespawnTransform);
	return true;
}