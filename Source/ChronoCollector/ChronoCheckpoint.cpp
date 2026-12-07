// Source/ChronoCollector/ChronoCheckpoint.cpp
#include "ChronoCheckpoint.h"
#include "ChronoCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"


AChronoCheckpoint::AChronoCheckpoint()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	CheckpointRoot = CreateDefaultSubobject<USceneComponent>(TEXT("CheckpointRoot"));
	SetRootComponent(CheckpointRoot);

	CheckpointTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("CheckpointTrigger"));
	CheckpointTrigger->SetupAttachment(CheckpointRoot);
	CheckpointTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CheckpointTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	CheckpointTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	CheckpointTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CheckpointTrigger->SetGenerateOverlapEvents(true);
	CheckpointTrigger->ShapeColor = FColor(255, 195, 55);

	RespawnAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("RespawnAnchor"));
	RespawnAnchor->SetupAttachment(CheckpointRoot);

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(CheckpointRoot);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 50.0f, 100.0f));
	BeaconLight->SetIntensity(StandbyIntensity);
	BeaconLight->SetAttenuationRadius(450.0f);
	BeaconLight->SetLightColor(StandbyLightColor);
	BeaconLight->SetCastShadows(false);

	RefreshTriggerPlacement();
}

void AChronoCheckpoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshTriggerPlacement();
}

void AChronoCheckpoint::RefreshTriggerPlacement()
{
	const FVector ActorOrigin = GetActorLocation();

	if (CheckpointTrigger)
	{
		// Ignore BP_Gramophone's (20, 20, 20) actor scale so trigger box stays exact 1:1 cm size
		CheckpointTrigger->SetUsingAbsoluteScale(true);
		CheckpointTrigger->SetWorldScale3D(FVector::OneVector);
		CheckpointTrigger->SetBoxExtent(TriggerBoxExtent);
		CheckpointTrigger->SetWorldLocation(ActorOrigin + TriggerLaneOffset + FVector(0.0f, 0.0f, 90.0f));
	}
	if (RespawnAnchor)
	{
		RespawnAnchor->SetUsingAbsoluteScale(true);
		RespawnAnchor->SetWorldScale3D(FVector::OneVector);
		RespawnAnchor->SetWorldLocation(ActorOrigin + TriggerLaneOffset + FVector(0.0f, 0.0f, 115.0f));
	}
	if (BeaconLight)
	{
		BeaconLight->SetWorldLocation(ActorOrigin + FVector(0.0f, 60.0f, 110.0f));
	}
}

void AChronoCheckpoint::BeginPlay()
{
	Super::BeginPlay();

	RefreshTriggerPlacement();
	CheckpointTrigger->OnComponentBeginOverlap.AddDynamic(this, &AChronoCheckpoint::OnTriggerOverlap);

	if (BeaconLight)
	{
		BeaconLight->SetIntensity(StandbyIntensity);
		BeaconLight->SetLightColor(StandbyLightColor);
	}

	if (bDisablePropMeshCollision)
	{
		TArray<UStaticMeshComponent*> MeshComps;
		GetComponents<UStaticMeshComponent>(MeshComps);
		for (UStaticMeshComponent* MeshComp : MeshComps)
		{
			if (MeshComp)
			{
				MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}
	}

	TArray<USceneComponent*> ChildScenes;
	GetComponents<USceneComponent>(ChildScenes);
	for (USceneComponent* Comp : ChildScenes)
	{
		if (!Comp) continue;
		const FString CompName = Comp->GetName();
		if (CompName.Contains(TEXT("Pivot_Platter")))
		{
			CachedPlatterPivot = Comp;
		}
		else if (CompName.Contains(TEXT("Pivot_Crank")))
		{
			CachedCrankPivot = Comp;
		}
	}
}

void AChronoCheckpoint::OnTriggerOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	AChronoCharacter* ChronoPlayer = Cast<AChronoCharacter>(OtherActor);
	if (!ChronoPlayer)
	{
		return;
	}

	FTransform TargetRespawn(FRotator::ZeroRotator, RespawnAnchor->GetComponentLocation(), FVector::OneVector);

	if (ChronoPlayer->TryRegisterCheckpoint(CheckpointOrder, TargetRespawn, bAllowBacktrackActivation))
	{
		if (!bIsActivated)
		{
			bIsActivated = true;

			if (BeaconLight)
			{
				BeaconLight->SetIntensity(ActiveIntensity);
				BeaconLight->SetLightColor(ActiveLightColor);
			}

			if (ActivationSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, ActivationSound, GetActorLocation());
			}

			if ((CachedPlatterPivot.IsValid() || CachedCrankPivot.IsValid()) && GetWorld())
			{
				GetWorld()->GetTimerManager().SetTimer(
					SpinTimerHandle,
					this,
					&AChronoCheckpoint::UpdateGramophoneSpin,
					SpinTimerInterval,
					true
				);
			}

			OnCheckpointActivatedBP(ChronoPlayer);
		}
	}
}

void AChronoCheckpoint::UpdateGramophoneSpin()
{
	if (CachedPlatterPivot.IsValid())
	{
		CachedPlatterPivot->AddLocalRotation(PlatterSpinSpeed * SpinTimerInterval);
	}
	if (CachedCrankPivot.IsValid())
	{
		CachedCrankPivot->AddLocalRotation(CrankSpinSpeed * SpinTimerInterval);
	}
}