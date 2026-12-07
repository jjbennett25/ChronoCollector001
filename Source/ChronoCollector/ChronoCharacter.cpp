#include "ChronoCharacter.h"
#include "ChronoRunManager.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "ChronoPaintballProjectile.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "InputCoreTypes.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

AChronoCharacter::AChronoCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	if (USkeletalMeshComponent* CharMesh = GetMesh())
	{
		CharMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
		CharMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		CharMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	}

	RifleSwayPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RifleSwayPivot"));
	RifleSwayPivot->SetupAttachment(GetMesh(), RifleAttachSocketName);
	RifleSwayPivot->SetUsingAbsoluteRotation(true);
	RifleSwayPivot->SetUsingAbsoluteScale(true);

	RifleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RifleMesh"));
	RifleMesh->SetupAttachment(RifleSwayPivot);
	RifleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RifleMesh->SetGenerateOverlapEvents(false);
	RifleMesh->SetRelativeLocation(FVector(27.4f, 0.0f, 11.1f));
	RifleMesh->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	RifleMesh->SetRelativeScale3D(FVector(0.38f, 0.38f, 0.38f));

	RifleMuzzlePoint = CreateDefaultSubobject<USceneComponent>(TEXT("RifleMuzzlePoint"));
	RifleMuzzlePoint->SetupAttachment(RifleMesh);
	RifleMuzzlePoint->SetRelativeLocation(FVector(-92.0f, 0.0f, -8.5f));
	RifleMuzzlePoint->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));

	PaintballPalette = {
		FLinearColor(0.0f, 0.92f, 1.0f, 1.0f), // Electric Cyan
		FLinearColor(1.0f, 0.48f, 0.05f, 1.0f), // Molten Amber
		FLinearColor(0.20f, 1.0f, 0.35f, 1.0f), // Venom Emerald
		FLinearColor(1.0f, 0.12f, 0.68f, 1.0f)  // Neon Magenta
	};

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> MuzzleFinder(TEXT("/Game/Paticles/Muzzle_P.Muzzle_P"));
	if (MuzzleFinder.Succeeded())
	{
		MuzzleFlashVFX = MuzzleFinder.Object;
	}

	ApplyMovementTuning();
}

void AChronoCharacter::AttachPivotToHandBone()
{
	USkeletalMeshComponent* CharMesh = GetMesh();
	if (!CharMesh || !RifleSwayPivot)
	{
		return;
	}

	// Auto-resolve socket or raw 'hand_r' bone so it never falls back to the character's feet
	FName ResolvedSocket = RifleAttachSocketName;
	if (!CharMesh->DoesSocketExist(ResolvedSocket))
	{
		if (CharMesh->DoesSocketExist(TEXT("hand_rSocket")))
		{
			ResolvedSocket = TEXT("hand_rSocket");
		}
		else if (CharMesh->DoesSocketExist(TEXT("hand_r")))
		{
			ResolvedSocket = TEXT("hand_r");
		}
	}

	RifleSwayPivot->SetUsingAbsoluteRotation(true);
	RifleSwayPivot->SetUsingAbsoluteScale(true);
	RifleSwayPivot->AttachToComponent(
		CharMesh,
		FAttachmentTransformRules::SnapToTargetNotIncludingScale,
		ResolvedSocket
	);
	RifleSwayPivot->SetRelativeLocation(FVector::ZeroVector);
	RifleSwayPivot->SetWorldRotation(FRotator(0.0f, TargetFacingOffsetYaw, 0.0f));
	RifleSwayPivot->SetWorldScale3D(FVector::OneVector);
}

void AChronoCharacter::BeginPlay()
{
	SetActorRotation(FRotator::ZeroRotator);
	if (Controller)
	{
			Controller->SetControlRotation(FRotator::ZeroRotator);
	}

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

	// Preserve whatever Yaw you set on Mesh inside BP_PlayerChar as the +X right-facing baseline!
	if (USkeletalMeshComponent* CharMesh = GetMesh())
	{
		BaseMeshYaw = CharMesh->GetRelativeRotation().Yaw;
	}

	// Attach pivot to hand_r WITHOUT overwriting RifleMesh's Viewport transform!
	AttachPivotToHandBone();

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

void AChronoCharacter::AddMovementInput(FVector WorldDirection, float ScaleValue, bool bForce)
{
	const float SignedX = WorldDirection.X * ScaleValue;
	if (FMath::Abs(SignedX) > 0.01f)
	{
		FacingSignX = (SignedX > 0.0f) ? 1.0f : -1.0f;
		TargetFacingOffsetYaw = (FacingSignX > 0.0f) ? 0.0f : 180.0f;
		WakeVisualMotionTimer();
	}

	// Hold Right-Click to plant feet and aim Left/Right in place
	if (bIsAiming && bStopMovementWhileAiming)
	{
		return;
	}

	Super::AddMovementInput(WorldDirection, ScaleValue, bForce);
}

void AChronoCharacter::MoveHorizontal(float AxisValue)
{
	if (Controller && !FMath::IsNearlyZero(AxisValue))
	{
		AddMovementInput(FVector(1.0f, 0.0f, 0.0f), AxisValue);
	}
}

void AChronoCharacter::StartAiming()
{
	bIsAiming = true;
	if (bStopMovementWhileAiming)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			if (MoveComp->IsMovingOnGround())
			{
				MoveComp->Velocity.X = 0.0f;
			}
		}
	}
	WakeVisualMotionTimer();
}

void AChronoCharacter::StopAiming()
{
	bIsAiming = false;
	WakeVisualMotionTimer();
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

	const float YawDelta = FMath::FindDeltaAngleDegrees(CurrentFacingOffsetYaw, TargetFacingOffsetYaw);
	CurrentFacingOffsetYaw = FMath::UnwindDegrees(CurrentFacingOffsetYaw + YawDelta * FMath::Clamp(Dt * 20.0f, 0.0f, 1.0f));

	FRotator MeshRot = CharMesh->GetRelativeRotation();
	MeshRot.Yaw = BaseMeshYaw + CurrentFacingOffsetYaw;
	CharMesh->SetRelativeRotation(MeshRot);

	float TargetRiflePitch = 0.0f;
	if (!bIsAiming)
	{
		if (!bOnGround)
		{
			const float VelZNorm = FMath::Clamp(Vel.Z / FMath::Max(100.0f, TunedJumpZVelocity), -1.2f, 1.0f);
			TargetRiflePitch = -VelZNorm * RifleAirLagPitchDeg;
		}
		if (LandingSquashAlpha > 0.001f)
		{
			LandingSquashAlpha = FMath::FInterpTo(LandingSquashAlpha, 0.0f, Dt, 12.0f);
			TargetRiflePitch -= 6.0f * LandingSquashAlpha;
		}
		else
		{
			LandingSquashAlpha = 0.0f;
		}
	}
	else
	{
		LandingSquashAlpha = 0.0f;
	}

	CurrentRifleDynPitch = FMath::FInterpTo(CurrentRifleDynPitch, TargetRiflePitch, Dt, 16.0f);
	RifleSwayPivot->SetWorldRotation(FRotator(CurrentRifleDynPitch, CurrentFacingOffsetYaw, 0.0f));

	const bool bAtRest = bOnGround
		&& FMath::Abs(Vel.X) <= 5.0f
		&& FMath::Abs(YawDelta) < 0.4f
		&& FMath::Abs(CurrentRifleDynPitch) < 0.2f
		&& LandingSquashAlpha <= 0.005f;

	if (bAtRest)
	{
		CurrentFacingOffsetYaw = TargetFacingOffsetYaw;
		CurrentRifleDynPitch = 0.0f;
		MeshRot.Yaw = BaseMeshYaw + TargetFacingOffsetYaw;
		CharMesh->SetRelativeRotation(MeshRot);
		RifleSwayPivot->SetWorldRotation(FRotator(0.0f, TargetFacingOffsetYaw, 0.0f));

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

void AChronoCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AChronoCharacter::StartAiming);
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &AChronoCharacter::StopAiming);
		PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AChronoCharacter::FirePaintball);
		PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &AChronoCharacter::FirePaintball);
	}
}

void AChronoCharacter::FirePaintball()
{
	UWorld* World = GetWorld();
	if (!World || PaintballPalette.Num() == 0)
	{
		return;
	}

	if (FMath::Abs(GetVelocity().X) > 10.0f)
	{
		FacingSignX = (GetVelocity().X >= 0.0f) ? 1.0f : -1.0f;
	}

	const FLinearColor ChosenColor = PaintballPalette[NextPaletteIndex % PaintballPalette.Num()];
	NextPaletteIndex = (NextPaletteIndex + 1) % PaintballPalette.Num();

	const FVector ShootDir(FacingSignX, 0.0f, 0.0f);

	// Spawn directly at the live world-space barrel tip & height of RifleMesh
	FVector SpawnLoc;
	if (RifleMesh && RifleMesh->GetStaticMesh())
	{
		const FBoxSphereBounds Bounds = RifleMesh->Bounds;
		SpawnLoc.X = Bounds.Origin.X + (FacingSignX * (Bounds.BoxExtent.X + 14.0f));
		SpawnLoc.Y = LockedPlaneY;
		SpawnLoc.Z = Bounds.Origin.Z - (Bounds.BoxExtent.Z * 0.10f);
	}
	else
	{
		SpawnLoc = GetActorLocation() + (ShootDir * 65.0f) + FVector(0.0f, 0.0f, 35.0f);
		SpawnLoc.Y = LockedPlaneY;
	}

	const FTransform SpawnXf(FRotator::ZeroRotator, SpawnLoc);
	AChronoPaintballProjectile* Proj = World->SpawnActorDeferred<AChronoPaintballProjectile>(
		AChronoPaintballProjectile::StaticClass(),
		SpawnXf,
		this,
		this,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);

	if (Proj)
	{
		if (GetCapsuleComponent())
		{
			GetCapsuleComponent()->IgnoreActorWhenMoving(Proj, true);
		}
		Proj->InitializeShot(ChosenColor, ShootDir, LockedPlaneY);
		Proj->FinishSpawning(SpawnXf);
	}

	if (MuzzleFlashVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, MuzzleFlashVFX, SpawnLoc, ShootDir.Rotation());
	}
}

void AChronoCharacter::TeleportToProceduralStart(const FVector& StartLocation, float InTrackY)
{
	LockedPlaneY = InTrackY;
	SetActorRotation(FRotator::ZeroRotator);
	if (Controller)
	{
		Controller->SetControlRotation(FRotator::ZeroRotator);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->bConstrainToPlane = true;
		MoveComp->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
		MoveComp->SetPlaneConstraintOrigin(FVector(0.0f, LockedPlaneY, 0.0f));
	}

	FVector CleanStart = StartLocation;
	CleanStart.Y = LockedPlaneY;
	SetActorLocation(CleanStart, false, nullptr, ETeleportType::TeleportPhysics);
	SetSafeRespawnTransform(FTransform(FRotator::ZeroRotator, CleanStart, FVector::OneVector));
	ActiveCheckpointOrder = -1;
}

float AChronoCharacter::TakeDamage(
	float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	double CurrentHP = 100.0;
	if (FDoubleProperty* HPProp = FindFProperty<FDoubleProperty>(GetClass(), TEXT("Health")))
	{
		CurrentHP = HPProp->GetPropertyValue_InContainer(this);
	}

	int32 RemainingLives = 1;
	if (AGameModeBase* GM = UGameplayStatics::GetGameMode(this))
	{
		if (FIntProperty* LivesProp = FindFProperty<FIntProperty>(GM->GetClass(), TEXT("Lives")))
		{
			RemainingLives = LivesProp->GetPropertyValue_InContainer(GM);
		}
	}

	if (CurrentHP <= 0.0)
	{
		if (RemainingLives <= 0)
		{
			if (UGameInstance* GI = GetGameInstance())
			{
				if (UChronoSessionSubsystem* Session = GI->GetSubsystem<UChronoSessionSubsystem>())
				{
					Session->ShowBlackoutGameOver(GetWorld());
				}
			}
		}
		else
		{
			RespawnAtSafePoint();
		}
	}

	return Applied;
}