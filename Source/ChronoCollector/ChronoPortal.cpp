#include "ChronoPortal.h"
#include "ChronoCharacter.h"
#include "ChronoPaintballProjectile.h"
#include "ChronoRunManager.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "UObject/ConstructorHelpers.h"

DECLARE_CYCLE_STAT(TEXT("Portal Frustum-Culled Capture"), STAT_ChronoPortal_Capture, STATGROUP_ChronoArtifact4);

AChronoPortal::AChronoPortal()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	PortalTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("PortalTrigger"));
	PortalTrigger->SetBoxExtent(FVector(70.0f, 130.0f, 138.0f));
	PortalTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PortalTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	PortalTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	PortalTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PortalTrigger->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	PortalTrigger->SetGenerateOverlapEvents(true);
	PortalTrigger->ShapeColor = FColor(0, 255, 210);
	SetRootComponent(PortalTrigger);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* CylMesh = CylFinder.Succeeded() ? CylFinder.Object : nullptr;

	auto InitGatePart = [this, CylMesh](const TCHAR* Name, const FRotator& RelRot, const FVector& RelLoc, const FVector& RelScale) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Comp->SetupAttachment(PortalTrigger);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->CastShadow = false;
		Comp->SetHiddenInSceneCapture(true);
		if (CylMesh) Comp->SetStaticMesh(CylMesh);
		Comp->SetRelativeLocation(RelLoc);
		Comp->SetRelativeRotation(RelRot);
		Comp->SetRelativeScale3D(RelScale);
		return Comp;
	};

	// 1. Floor Pedestal Base (sits flush on platform deck at Z = -138)
	PortalPedestalMesh = InitGatePart(TEXT("PortalPedestalMesh"), FRotator::ZeroRotator, FVector(0.0f, 0.0f, -130.0f), FVector(1.4f, 2.15f, 0.16f));

	// 2. Upright 276 cm Tall Steampunk Brass Outer Oval Frame (Pitch=90 turns Cylinder into an upright oval arch!)
	const FRotator UprightOvalRot(90.0f, 0.0f, 0.0f);
	PortalBrassFrameMesh = InitGatePart(TEXT("PortalBrassFrameMesh"), UprightOvalRot, FVector::ZeroVector, FVector(2.76f, 1.88f, 0.05f));

	// 3. Glowing Neon Energy Inner Bezel (258 cm Tall, protrudes 1 cm proud of Brass Frame)
	PortalEnergyRimMesh = InitGatePart(TEXT("PortalEnergyRimMesh"), UprightOvalRot, FVector::ZeroVector, FVector(2.58f, 1.70f, 0.07f));

	// 4. Inner 242 cm Tall Portal Window Lens (protrudes 1 cm proud of Energy Rim so zero Z-fighting)
	PortalSurfaceMesh = InitGatePart(TEXT("PortalSurfaceMesh"), UprightOvalRot, FVector::ZeroVector, FVector(2.42f, 1.54f, 0.09f));

	PortalCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PortalCapture"));
	PortalCapture->SetupAttachment(PortalTrigger);
	PortalCapture->bCaptureEveryFrame = false;
	PortalCapture->bCaptureOnMovement = false;

	ExitDirectionArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("ExitDirectionArrow"));
	ExitDirectionArrow->SetupAttachment(PortalTrigger);
	ExitDirectionArrow->SetRelativeLocation(FVector(120.0f, 0.0f, -20.0f));

	PortalBeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PortalBeaconLight"));
	PortalBeaconLight->SetupAttachment(PortalTrigger);
	PortalBeaconLight->SetRelativeLocation(FVector(45.0f, 60.0f, 20.0f));
	PortalBeaconLight->SetIntensity(5200.0f);
	PortalBeaconLight->SetAttenuationRadius(620.0f);
	PortalBeaconLight->SetLightColor(FLinearColor(0.0f, 0.85f, 1.0f));
	PortalBeaconLight->SetCastShadows(false);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BrassFinder(TEXT("/Game/Materials/M_SteampunkBrass.M_SteampunkBrass"));
	if (BrassFinder.Succeeded())
	{
		BrassFrameMat = BrassFinder.Object;
		PortalPedestalMesh->SetMaterial(0, BrassFrameMat);
		PortalBrassFrameMesh->SetMaterial(0, BrassFrameMat);
	}

	static ConstructorHelpers::FObjectFinder<UTextureRenderTarget2D> RT1Finder(TEXT("/Game/Portals/RT1.RT1"));
	if (RT1Finder.Succeeded()) SlotRT1 = RT1Finder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat1Finder(TEXT("/Game/Portals/RT1_Mat.RT1_Mat"));
	if (Mat1Finder.Succeeded()) SlotMat1 = Mat1Finder.Object;

	static ConstructorHelpers::FObjectFinder<UTextureRenderTarget2D> RT2Finder(TEXT("/Game/Portals/RT2.RT2"));
	if (RT2Finder.Succeeded()) SlotRT2 = RT2Finder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat2Finder(TEXT("/Game/Portals/RT2_Mat.RT2_Mat"));
	if (Mat2Finder.Succeeded()) SlotMat2 = Mat2Finder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EmissiveFinder(TEXT("/Game/Materials/Projectile_Color.Projectile_Color"));
	if (EmissiveFinder.Succeeded()) EmissiveGateBaseMat = EmissiveFinder.Object;
}

void AChronoPortal::ConfigurePortalPair(AChronoPortal* TargetPortal, bool bSecondarySlot)
{
	PortalRole = EChronoPortalRole::Traversal;
	LinkedPortal = TargetPortal;
	bUseSecondaryRenderSlot = bSecondarySlot;
	ApplyPortalVisuals();
}

void AChronoPortal::ConfigureAsBookendGate(EChronoPortalRole InRole)
{
	PortalRole = InRole;
	LinkedPortal = nullptr;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CaptureTimerHandle);
	}
	ApplyPortalVisuals();
}

void AChronoPortal::ApplyPortalVisuals()
{
	if (BrassFrameMat)
	{
		if (PortalPedestalMesh) PortalPedestalMesh->SetMaterial(0, BrassFrameMat);
		if (PortalBrassFrameMesh) PortalBrassFrameMesh->SetMaterial(0, BrassFrameMat);
	}

	FLinearColor RimColor(0.0f, 0.88f, 1.0f, 1.0f); // Cyan default
	if (PortalRole == EChronoPortalRole::EndVictoryGate)
	{
		RimColor = FLinearColor(0.15f, 1.0f, 0.40f, 1.0f); // Emerald Victory Gate
	}
	else if (PortalRole == EChronoPortalRole::Traversal && bUseSecondaryRenderSlot)
	{
		RimColor = FLinearColor(1.0f, 0.50f, 0.08f, 1.0f); // Molten Amber Exit Portal
	}

	if (PortalBeaconLight)
	{
		PortalBeaconLight->SetLightColor(RimColor);
		PortalBeaconLight->SetIntensity(6000.0f);
		PortalBeaconLight->SetAttenuationRadius(680.0f);
	}

	if (PortalEnergyRimMesh && EmissiveGateBaseMat)
	{
		if (UMaterialInstanceDynamic* RimMID = UMaterialInstanceDynamic::Create(EmissiveGateBaseMat, this))
		{
			RimMID->SetVectorParameterValue(TEXT("ProjColor"), RimColor);
			RimMID->SetScalarParameterValue(TEXT("Intensity"), 6.5f);
			PortalEnergyRimMesh->SetMaterial(0, RimMID);
		}
	}

	if (PortalRole == EChronoPortalRole::StartArrivalGate || PortalRole == EChronoPortalRole::EndVictoryGate)
	{
		if (PortalSurfaceMesh && EmissiveGateBaseMat)
		{
			if (UMaterialInstanceDynamic* CoreMID = UMaterialInstanceDynamic::Create(EmissiveGateBaseMat, this))
			{
				CoreMID->SetVectorParameterValue(TEXT("ProjColor"), RimColor * 0.45f);
				CoreMID->SetScalarParameterValue(TEXT("Intensity"), 3.2f);
				PortalSurfaceMesh->SetMaterial(0, CoreMID);
			}
		}
		return;
	}

	UMaterialInterface* ChosenMat = bUseSecondaryRenderSlot ? SlotMat2 : SlotMat1;
	if (PortalSurfaceMesh && ChosenMat)
	{
		PortalSurfaceMesh->SetMaterial(0, ChosenMat);
	}
}

void AChronoPortal::BeginPlay()
{
	Super::BeginPlay();

	ApplyPortalVisuals();
	PortalTrigger->OnComponentBeginOverlap.AddDynamic(this, &AChronoPortal::OnPortalOverlap);

	if (PortalRole == EChronoPortalRole::Traversal && GetWorld())
	{
		const float Interval = 1.0f / FMath::Clamp(ActiveCaptureFPS, 10.0f, 60.0f);
		GetWorld()->GetTimerManager().SetTimer(
			CaptureTimerHandle,
			this,
			&AChronoPortal::EvaluateAndCapturePortalView,
			Interval,
			true
		);
	}
}

void AChronoPortal::EvaluateAndCapturePortalView()
{
	SCOPE_CYCLE_COUNTER(STAT_ChronoPortal_Capture);
	TRACE_CPUPROFILER_EVENT_SCOPE(AChronoPortal::EvaluateAndCapturePortalView);

	if (PortalRole != EChronoPortalRole::Traversal || !LinkedPortal || !LinkedPortal->PortalCapture || !PortalSurfaceMesh)
	{
		return;
	}

	if (!PortalSurfaceMesh->WasRecentlyRendered(0.25f))
	{
		return;
	}

	APlayerCameraManager* CamMgr = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!CamMgr)
	{
		return;
	}

	const FVector CamLoc = CamMgr->GetCameraLocation();
	if (FVector::DistSquared(CamLoc, GetActorLocation()) > FMath::Square(MaxCaptureDistance))
	{
		return;
	}

	UTextureRenderTarget2D* MyDisplayRT = bUseSecondaryRenderSlot ? SlotRT2 : SlotRT1;
	if (!MyDisplayRT)
	{
		return;
	}

	const FVector PortalDelta = LinkedPortal->GetActorLocation() - GetActorLocation();
	LinkedPortal->PortalCapture->TextureTarget = MyDisplayRT;
	LinkedPortal->PortalCapture->SetWorldLocationAndRotation(CamLoc + PortalDelta, CamMgr->GetCameraRotation());
	LinkedPortal->PortalCapture->CaptureScene();
}

void AChronoPortal::MarkActorRecentlyTeleported(AActor* TeleportedActor)
{
	if (TeleportedActor && GetWorld())
	{
		TeleportCooldownMap.Add(TeleportedActor, GetWorld()->GetTimeSeconds() + TeleportCooldownSeconds);
	}
}

void AChronoPortal::OnPortalOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!OtherActor || !GetWorld())
	{
		return;
	}

	if (PortalRole == EChronoPortalRole::EndVictoryGate)
	{
		if (!bVictoryTriggered)
		{
			if (AChronoCharacter* ChronoPlayer = Cast<AChronoCharacter>(OtherActor))
			{
				bVictoryTriggered = true;

				if (UCharacterMovementComponent* MoveComp = ChronoPlayer->GetCharacterMovement())
				{
					MoveComp->StopActiveMovement();
					MoveComp->StopMovementImmediately();
					MoveComp->DisableMovement();
				}

				if (UGameInstance* GI = GetWorld()->GetGameInstance())
				{
					if (UChronoSessionSubsystem* Session = GI->GetSubsystem<UChronoSessionSubsystem>())
					{
						Session->ShowLevelVictoryOverlay(GetWorld());
						return;
					}
				}
			}
		}
		return;
	}

	if (PortalRole == EChronoPortalRole::StartArrivalGate || !LinkedPortal)
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (const double* Expiry = TeleportCooldownMap.Find(OtherActor))
	{
		if (Now < *Expiry)
		{
			return;
		}
	}

	FVector ExitDir = LinkedPortal->ExitDirectionArrow->GetForwardVector();
	ExitDir.Y = 0.0f;
	if (!ExitDir.Normalize())
	{
		ExitDir = FVector(1.0f, 0.0f, 0.0f);
	}

	FVector DestLoc = LinkedPortal->ExitDirectionArrow->GetComponentLocation();

	if (AChronoCharacter* ChronoPlayer = Cast<AChronoCharacter>(OtherActor))
	{
		MarkActorRecentlyTeleported(ChronoPlayer);
		LinkedPortal->MarkActorRecentlyTeleported(ChronoPlayer);

		DestLoc.Y = ChronoPlayer->LockedPlaneY;
		const float EntrySpeed = FMath::Max(450.0f, ChronoPlayer->GetVelocity().Size());

		ChronoPlayer->SetActorLocation(DestLoc, false, nullptr, ETeleportType::TeleportPhysics);
		ChronoPlayer->SnapToMovementPlane();

		if (UCharacterMovementComponent* MoveComp = ChronoPlayer->GetCharacterMovement())
		{
			MoveComp->Velocity = ExitDir * EntrySpeed;
		}
		return;
	}

	if (AChronoPaintballProjectile* Paintball = Cast<AChronoPaintballProjectile>(OtherActor))
	{
		MarkActorRecentlyTeleported(Paintball);
		LinkedPortal->MarkActorRecentlyTeleported(Paintball);

		DestLoc.Y = Paintball->GetActorLocation().Y;
		Paintball->SetActorLocation(DestLoc, false, nullptr, ETeleportType::TeleportPhysics);

		if (Paintball->ProjectileMovement)
		{
			const float Speed = Paintball->ProjectileMovement->Velocity.Size();
			Paintball->ProjectileMovement->Velocity = ExitDir * Speed;
		}
	}
}