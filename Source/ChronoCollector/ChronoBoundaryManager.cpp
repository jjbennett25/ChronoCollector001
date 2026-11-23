#include "ChronoBoundaryManager.h"
#include "ChronoCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AChronoBoundaryManager::AChronoBoundaryManager()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	BoundsRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BoundsRoot"));
	SetRootComponent(BoundsRoot);

	auto InitBlockingWall = [this](const TCHAR* Name) -> UBoxComponent*
	{
		UBoxComponent* Wall = CreateDefaultSubobject<UBoxComponent>(Name);
		Wall->SetupAttachment(BoundsRoot);
		Wall->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Wall->SetCollisionObjectType(ECC_WorldStatic);
		Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
		Wall->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		Wall->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
		// Never block Camera or Visibility so SpringArm never snaps inward near boundaries
		Wall->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Wall->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Wall->ShapeColor = FColor(0, 210, 255);
		return Wall;
	};

	LeftWall = InitBlockingWall(TEXT("LeftWall"));
	RightWall = InitBlockingWall(TEXT("RightWall"));
	CeilingWall = InitBlockingWall(TEXT("CeilingWall"));

	KillZoneTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("KillZoneTrigger"));
	KillZoneTrigger->SetupAttachment(BoundsRoot);
	KillZoneTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	KillZoneTrigger->SetCollisionObjectType(ECC_WorldStatic);
	KillZoneTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	KillZoneTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	KillZoneTrigger->SetGenerateOverlapEvents(true);
	KillZoneTrigger->ShapeColor = FColor(255, 45, 45);

	RebuildBoundaryBoxes();
}

void AChronoBoundaryManager::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildBoundaryBoxes();
}

void AChronoBoundaryManager::BeginPlay()
{
	Super::BeginPlay();
	RebuildBoundaryBoxes();
	KillZoneTrigger->OnComponentBeginOverlap.AddDynamic(this, &AChronoBoundaryManager::OnKillZoneOverlap);
}

void AChronoBoundaryManager::ConfigureBounds(float InMinX, float InMaxX, float InKillZ, float InMaxZ, float InTrackY)
{
	MinX = InMinX;
	MaxX = FMath::Max(InMinX + 500.0f, InMaxX);
	KillZ = InKillZ;
	MaxZ = FMath::Max(InKillZ + 500.0f, InMaxZ);
	TrackY = InTrackY;
	RebuildBoundaryBoxes();
}

void AChronoBoundaryManager::RebuildBoundaryBoxes()
{
	const float WallHalfThick = 100.0f;
	const float KillHalfHeight = 300.0f;
	const float CenterX = 0.5f * (MinX + MaxX);
	const float HalfSpanX = FMath::Max(250.0f, 0.5f * (MaxX - MinX)) + WallHalfThick * 2.0f;
	const float CenterZ = 0.5f * (KillZ + MaxZ);
	const float HalfSpanZ = FMath::Max(250.0f, 0.5f * (MaxZ - KillZ)) + 400.0f;

	if (LeftWall)
	{
		LeftWall->SetWorldLocation(FVector(MinX - WallHalfThick, TrackY, CenterZ));
		LeftWall->SetBoxExtent(FVector(WallHalfThick, DepthHalfExtentY, HalfSpanZ));
	}
	if (RightWall)
	{
		RightWall->SetWorldLocation(FVector(MaxX + WallHalfThick, TrackY, CenterZ));
		RightWall->SetBoxExtent(FVector(WallHalfThick, DepthHalfExtentY, HalfSpanZ));
	}
	if (CeilingWall)
	{
		CeilingWall->SetWorldLocation(FVector(CenterX, TrackY, MaxZ + WallHalfThick));
		CeilingWall->SetBoxExtent(FVector(HalfSpanX, DepthHalfExtentY, WallHalfThick));
	}
	if (KillZoneTrigger)
	{
		KillZoneTrigger->SetWorldLocation(FVector(CenterX, TrackY, KillZ - KillHalfHeight));
		KillZoneTrigger->SetBoxExtent(FVector(HalfSpanX + 1000.0f, DepthHalfExtentY, KillHalfHeight));
	}
}

void AChronoBoundaryManager::OnKillZoneOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this)
	{
		return;
	}

	if (AChronoCharacter* ChronoPlayer = Cast<AChronoCharacter>(OtherActor))
	{
		if (bRecoveryOnCooldown)
		{
			return;
		}

		bRecoveryOnCooldown = true;
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				RecoveryCooldownTimer,
				this,
				&AChronoBoundaryManager::ClearRecoveryCooldown,
				0.25f,
				false
			);
		}

		// 1. Teleport cleanly back to active checkpoint first so camera & HUD stay intact
		ChronoPlayer->RespawnAtSafePoint();

		if (FallRecoverySound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, FallRecoverySound, ChronoPlayer->GetActorLocation());
		}

		// 2. Apply optional hazard damage so BP_PlayerChar's Shield/Health & Lives system reacts naturally
		if (FallDamagePenalty > 0.0f)
		{
			UGameplayStatics::ApplyDamage(ChronoPlayer, FallDamagePenalty, nullptr, this, UDamageType::StaticClass());
		}
		return;
	}

	if (bCleanupFallenEnemies && OtherActor->IsA<APawn>())
	{
		OtherActor->Destroy();
	}
}

void AChronoBoundaryManager::ClearRecoveryCooldown()
{
	bRecoveryOnCooldown = false;
}