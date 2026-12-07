#include "ChronoEnemyCharacter.h"
#include "ChronoCharacter.h"
#include "TacticalMemoryComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"

AChronoEnemyCharacter::AChronoEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	if (UCapsuleComponent* Cap = GetCapsuleComponent())
	{
		Cap->SetGenerateOverlapEvents(true);
	}

	PlayerContactBox = CreateDefaultSubobject<UBoxComponent>(TEXT("PlayerContactBox"));
	PlayerContactBox->SetupAttachment(GetCapsuleComponent());
	PlayerContactBox->SetBoxExtent(FVector(48.0f, 110.0f, 84.0f));
	PlayerContactBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PlayerContactBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	PlayerContactBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PlayerContactBox->SetGenerateOverlapEvents(true);

	if (USkeletalMeshComponent* SkelMesh = GetMesh())
	{
		SkelMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
		SkelMesh->SetRelativeRotation(FRotator(0.0f, MeshForwardYawOffset, 0.0f));
		SkelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		// Tick pose immediately even off-screen so animations & bone orientations are active from second zero
		SkelMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = false;
		MoveComp->bRunPhysicsWithNoController = true;
		MoveComp->MaxWalkSpeed = PatrolWalkSpeed;
	}
}

void AChronoEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	CurrentEnemyHealth = EnemyMaxHealth;
	PatrolSignX = 1.0f; // Start walking & facing Right (+X) immediately
	SetActorRotation(FRotator::ZeroRotator);

	if (UCapsuleComponent* Cap = GetCapsuleComponent())
	{
		Cap->SetGenerateOverlapEvents(true);
	}

	if (PlayerContactBox)
	{
		PlayerContactBox->OnComponentBeginOverlap.AddDynamic(this, &AChronoEnemyCharacter::OnPlayerContactOverlap);
	}

	if (bSnapToPlayableTrackY)
	{
		FVector Loc = GetActorLocation();
		Loc.Y = TargetTrackY;
		SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);

		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->bConstrainToPlane = true;
			MoveComp->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
			MoveComp->SetPlaneConstraintOrigin(FVector(0.0f, TargetTrackY, 0.0f));
			MoveComp->bSnapToPlaneAtStart = true;
		}
	}

	USkeletalMeshComponent* SkelMesh = GetMesh();
	if (SkelMesh && SkelMesh->GetSkeletalMeshAsset() != nullptr)
	{
		SkelMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		SkelMesh->SetRelativeRotation(FRotator(0.0f, MeshForwardYawOffset, 0.0f));

		TArray<UStaticMeshComponent*> StaticComps;
		GetComponents<UStaticMeshComponent>(StaticComps);
		for (UStaticMeshComponent* Comp : StaticComps)
		{
			if (Comp && Comp->GetName().Contains(TEXT("Cube")))
			{
				Comp->SetHiddenInGame(true);
				Comp->SetVisibility(false);
				Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}

		// Start Walking animation IMMEDIATELY at PlayRate 1.0 on level start!
		if (WalkAnimationSequence)
		{
			SkelMesh->PlayAnimation(WalkAnimationSequence, true);
			if (UAnimSingleNodeInstance* SingleNode = SkelMesh->GetSingleNodeInstance())
			{
				SingleNode->SetPlayRate(1.0f);
			}
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			VisualTimerHandle,
			this,
			&AChronoEnemyCharacter::UpdateEnemyBrainAndVisuals,
			PatrolTimerInterval,
			true
		);
	}
}

void AChronoEnemyCharacter::OnPlayerContactOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (bIsDead || !OtherActor || !GetWorld())
	{
		return;
	}

	AChronoCharacter* Player = Cast<AChronoCharacter>(OtherActor);
	if (!Player)
	{
		return;
	}

	if (Player->GetVelocity().Z < -30.0f && Player->GetActorLocation().Z > (GetActorLocation().Z + 55.0f))
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextAllowedContactTime)
	{
		return;
	}
	NextAllowedContactTime = Now + ContactDamageCooldown;

	if (ContactDamageAmount > 0.0f)
	{
		UGameplayStatics::ApplyDamage(Player, ContactDamageAmount, GetController(), this, UDamageType::StaticClass());
	}

	const float PushDirX = (Player->GetActorLocation().X >= GetActorLocation().X) ? 1.0f : -1.0f;
	Player->LaunchCharacter(FVector(PushDirX * 380.0f, 0.0f, 260.0f), true, true);
}

bool AChronoEnemyCharacter::HasSafeFloorAhead(float DirX) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyLedgeCheck), false, this);
	const FVector Origin = GetActorLocation();

	// 1. Check wall obstacle slightly above waist so floor seams never block patrol
	FHitResult WallHit;
	const FVector WallStart = Origin + FVector(0.0f, 0.0f, 20.0f);
	if (World->LineTraceSingleByChannel(WallHit, WallStart, WallStart + FVector(DirX * 55.0f, 0.0f, 0.0f), ECC_Visibility, Params))
	{
		return false;
	}

	// 2. Check solid platform floor 48 cm ahead so skeletons turn cleanly at platform ledges
	FHitResult FloorHit;
	const FVector LedgeStart = Origin + FVector(DirX * 48.0f, 0.0f, 20.0f);
	const FVector LedgeEnd = LedgeStart - FVector(0.0f, 0.0f, 175.0f);
	return World->LineTraceSingleByChannel(FloorHit, LedgeStart, LedgeEnd, ECC_Visibility, Params);
}

void AChronoEnemyCharacter::UpdateEnemyBrainAndVisuals()
{
	UWorld* World = GetWorld();
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	USkeletalMeshComponent* SkelMesh = GetMesh();
	if (!World || !MoveComp)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();

	if (bEnableAutonomousPlatformPatrol && MoveComp->IsMovingOnGround() && Now >= KnockbackLockUntilTime)
	{
		float DesiredDirX = PatrolSignX;
		bool bChasingPlayer = false;

		if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			const FVector Delta = PlayerPawn->GetActorLocation() - GetActorLocation();
			// Sight Check: must be facing toward the player (or already alerted!) within range
			const float CurrentForwardSign = (FMath::Cos(FMath::DegreesToRadians(GetActorRotation().Yaw)) >= 0.0f) ? 1.0f : -1.0f;
			const bool bPlayerInFront = (Delta.X * CurrentForwardSign) >= -80.0f;
			const bool bWithinSight = bPlayerInFront && (FMath::Abs(Delta.X) <= SightChaseRange && FMath::Abs(Delta.Z) <= 240.0f);
			const bool bAlerted = (Now < AlertedUntilTime && FMath::Abs(Delta.X) <= SightChaseRange * 1.5f);

			if (bWithinSight || bAlerted)
			{
				bChasingPlayer = true;
				AlertedUntilTime = FMath::Max(AlertedUntilTime, Now + 3.0);
				DesiredDirX = (Delta.X >= 0.0f) ? 1.0f : -1.0f;
			}
		}

		const float TargetSpeed = bChasingPlayer ? AlertChaseSpeed : PatrolWalkSpeed;
		MoveComp->MaxWalkSpeed = TargetSpeed;

		// Rotate the Actor itself (0 = Right +X, 180 = Left -X) so BOTH the mesh and AI Sight Cone face travel direction!
		SetActorRotation(FRotator(0.0f, (DesiredDirX >= 0.0f) ? 0.0f : 180.0f, 0.0f));

		if (HasSafeFloorAhead(DesiredDirX))
		{
			// Maintain steady horizontal velocity directly so BrakingDeceleration never halts patrol between timer ticks
			MoveComp->Velocity.X = DesiredDirX * TargetSpeed;
		}
		else
		{
			if (!bChasingPlayer)
			{
				PatrolSignX = -PatrolSignX;
				SetActorRotation(FRotator(0.0f, (PatrolSignX >= 0.0f) ? 0.0f : 180.0f, 0.0f));
				MoveComp->Velocity.X = PatrolSignX * TargetSpeed;
			}
			else
			{
				// Halt safely at the brink of a gap while tracking the player
				MoveComp->Velocity.X = 0.0f;
			}
		}
	}

	if (SkelMesh)
	{
		if (UAnimSingleNodeInstance* SingleNode = SkelMesh->GetSingleNodeInstance())
		{
			const float SpeedX = FMath::Abs(GetVelocity().X);
			const float PlayRate = (SpeedX > 10.0f)
				? FMath::Clamp(SpeedX / PatrolWalkSpeed, 0.75f, 1.85f)
				: 0.0f;
			SingleNode->SetPlayRate(PlayRate);
		}
	}
}

float AChronoEnemyCharacter::TakeDamage(
	float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser)
{
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (bIsDead || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	CurrentEnemyHealth -= DamageAmount;

	if (UWorld* World = GetWorld())
	{
		const double Now = World->GetTimeSeconds();
		AlertedUntilTime = Now + 5.0;
		KnockbackLockUntilTime = Now + 0.25; // Let knockback arc play cleanly for 0.25s before resuming sprint
	}

	if (DamageCauser)
	{
		const float KnockSignX = (GetActorLocation().X >= DamageCauser->GetActorLocation().X) ? 1.0f : -1.0f;
		LaunchCharacter(FVector(KnockSignX * 160.0f, 0.0f, 110.0f), true, false);
	}

	if (AController* MyController = GetController())
	{
		if (UTacticalMemoryComponent* MemComp = MyController->FindComponentByClass<UTacticalMemoryComponent>())
		{
			if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
			{
				MemComp->RecordTargetLost(PlayerPawn, PlayerPawn->GetActorLocation(), 5.0f);
			}
		}
	}

	if (CurrentEnemyHealth <= 0.0f)
	{
		HandleDefeat();
	}

	return DamageAmount;
}

void AChronoEnemyCharacter::HandleDefeat()
{
	if (bIsDead)
	{
		return;
	}
	bIsDead = true;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VisualTimerHandle);
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (APlayerState* PS = PC->PlayerState)
		{
			if (UFunction* AddScoreFunc = PS->FindFunction(TEXT("AddScore")))
			{
				if (AddScoreFunc->ParmsSize == sizeof(int32))
				{
					int32 PointsParam = DefeatScorePoints;
					PS->ProcessEvent(AddScoreFunc, &PointsParam);
				}
			}
		}
	}

	if (bTriggerVictoryOnDefeat)
	{
		if (AGameModeBase* GM = UGameplayStatics::GetGameMode(this))
		{
			if (UFunction* VictoryFunc = GM->FindFunction(TEXT("TriggerVictory")))
			{
				if (VictoryFunc->ParmsSize == 0)
				{
					GM->ProcessEvent(VictoryFunc, nullptr);
				}
			}
		}
	}

	OnEnemyDefeatedBP();
	Destroy();
}