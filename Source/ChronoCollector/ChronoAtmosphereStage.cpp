#include "ChronoAtmosphereStage.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AChronoAtmosphereStage::AChronoAtmosphereStage()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	StageRoot = CreateDefaultSubobject<USceneComponent>(TEXT("StageRoot"));
	SetRootComponent(StageRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	auto InitHISM = [this](const TCHAR* Name, UStaticMesh* DefaultMesh) -> UHierarchicalInstancedStaticMeshComponent*
	{
		UHierarchicalInstancedStaticMeshComponent* HISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name);
		HISM->SetupAttachment(StageRoot);
		HISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HISM->SetGenerateOverlapEvents(false);
		HISM->CastShadow = false;
		if (DefaultMesh)
		{
			HISM->SetStaticMesh(DefaultMesh);
		}
		return HISM;
	};

	GirdersHISM = InitHISM(TEXT("GirdersHISM"), CubeFinder.Object);
	SteamPipesHISM = InitHISM(TEXT("SteamPipesHISM"), CylinderFinder.Object);
	ClockworkTeethHISM = InitHISM(TEXT("ClockworkTeethHISM"), CubeFinder.Object);
	ClockworkHubsHISM = InitHISM(TEXT("ClockworkHubsHISM"), CylinderFinder.Object);

	HeroGearPivot = CreateDefaultSubobject<USceneComponent>(TEXT("HeroGearPivot"));
	HeroGearPivot->SetupAttachment(StageRoot);

	HeroGearSpokesHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("HeroGearSpokesHISM"));
	HeroGearSpokesHISM->SetupAttachment(HeroGearPivot);
	HeroGearSpokesHISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeroGearSpokesHISM->SetGenerateOverlapEvents(false);
	HeroGearSpokesHISM->CastShadow = false;
	if (CubeFinder.Object)
	{
		HeroGearSpokesHISM->SetStaticMesh(CubeFinder.Object);
	}

	for (int32 i = 0; i < NumLanternLights; ++i)
	{
		const FName LightName = *FString::Printf(TEXT("WarmLantern_%d"), i);
		UPointLightComponent* Lantern = CreateDefaultSubobject<UPointLightComponent>(LightName);
		Lantern->SetupAttachment(StageRoot);
		Lantern->SetCastShadows(false);
		WarmLanterns.Add(Lantern);
	}
}

void AChronoAtmosphereStage::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildStage();
}

void AChronoAtmosphereStage::BeginPlay()
{
	Super::BeginPlay();
	RebuildStage();

	if (FMath::Abs(HeroGearSpinDegPerSec) > KINDA_SMALL_NUMBER && GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(
			HeroGearTimerHandle,
			this,
			&AChronoAtmosphereStage::UpdateHeroGearSpin,
			GearSpinInterval,
			true
		);
	}
}

void AChronoAtmosphereStage::RebuildStage()
{
	GirdersHISM->ClearInstances();
	SteamPipesHISM->ClearInstances();
	ClockworkTeethHISM->ClearInstances();
	ClockworkHubsHISM->ClearInstances();
	HeroGearSpokesHISM->ClearInstances();

	if (DarkIronMaterial)
	{
		GirdersHISM->SetMaterial(0, DarkIronMaterial);
		ClockworkTeethHISM->SetMaterial(0, DarkIronMaterial);
	}
	if (BrassMaterial)
	{
		SteamPipesHISM->SetMaterial(0, BrassMaterial);
		ClockworkHubsHISM->SetMaterial(0, BrassMaterial);
		HeroGearSpokesHISM->SetMaterial(0, BrassMaterial);
	}

	FRandomStream Stream(StageSeed);
	const float SpanZ = FMath::Max(600.0f, StageMaxZ - StageMinZ);
	const float MidZ = 0.5f * (StageMinZ + StageMaxZ);

	// 1. Midground Vertical Iron Columns, Horizontal Catwalk Girders & Flanged Brass Steam Pipes
	int32 ColIdx = 0;
	for (float X = StageMinX; X <= StageMaxX; X += ColumnSpacingX, ++ColIdx)
	{
		// Tall iron structural column
		const FTransform ColumnXf(
			FRotator::ZeroRotator,
			FVector(X, MidgroundPipesY - 40.0f, MidZ),
			FVector(0.42f, 0.42f, SpanZ / 100.0f)
		);
		GirdersHISM->AddInstance(ColumnXf, true);

		// Companion brass steam pipe offset beside every column + flange collars
		const float PipeX = X + ((ColIdx % 2 == 0) ? 85.0f : -85.0f);
		const FTransform PipeXf(
			FRotator::ZeroRotator,
			FVector(PipeX, MidgroundPipesY, MidZ),
			FVector(0.24f, 0.24f, SpanZ / 100.0f)
		);
		SteamPipesHISM->AddInstance(PipeXf, true);

		for (float FlangeZ = StageMinZ + 300.0f; FlangeZ < StageMaxZ; FlangeZ += 650.0f)
		{
			const FTransform FlangeXf(
				FRotator::ZeroRotator,
				FVector(PipeX, MidgroundPipesY, FlangeZ),
				FVector(0.38f, 0.38f, 0.14f)
			);
			SteamPipesHISM->AddInstance(FlangeXf, true);
		}
	}

	// Horizontal cross-girders & brass conduits every 850 cm vertically
	const float SpanX = FMath::Max(600.0f, StageMaxX - StageMinX);
	const float CenterX = 0.5f * (StageMinX + StageMaxX);
	for (float Z = StageMinZ + 450.0f; Z <= StageMaxZ - 200.0f; Z += 850.0f)
	{
		const FTransform BeamXf(
			FRotator::ZeroRotator,
			FVector(CenterX, MidgroundPipesY - 55.0f, Z),
			FVector(SpanX / 100.0f, 0.35f, 0.30f)
		);
		GirdersHISM->AddInstance(BeamXf, true);
	}

	// 2. Deep Clockwork Gear Assemblies (Between MidgroundPipesY and Y=-900 Wall)
	const int32 NumBackgroundGears = 9;
	for (int32 i = 0; i < NumBackgroundGears; ++i)
	{
		const float Alpha = (static_cast<float>(i) + 0.5f) / static_cast<float>(NumBackgroundGears);
		const float GearX = FMath::Lerp(StageMinX + 400.0f, StageMaxX - 400.0f, Alpha) + Stream.FRandRange(-180.0f, 180.0f);
		const float GearZ = Stream.FRandRange(StageMinZ + 550.0f, StageMaxZ - 550.0f);
		const float Radius = Stream.FRandRange(220.0f, 420.0f);
		const int32 Teeth = Stream.RandRange(12, 18);
		AddProceduralGear(FVector(GearX, DeepClockworkY, GearZ), Radius, Teeth, 28.0f);
	}

	// 3. Giant Revolving Hero Clockwork Wheel at Center of Level
	const FVector HeroCenter(CenterX, DeepClockworkY + 50.0f, MidZ * 0.65f);
	HeroGearPivot->SetWorldLocation(HeroCenter);
	HeroGearPivot->SetRelativeRotation(FQuat::Identity);

	const float HeroRadius = 560.0f;
	const int32 HeroTeeth = 20;
	for (int32 t = 0; t < HeroTeeth; ++t)
	{
		const float Angle = (UE_TWO_PI * static_cast<float>(t)) / static_cast<float>(HeroTeeth);
		const FVector LocalPos(HeroRadius * FMath::Cos(Angle), 0.0f, HeroRadius * FMath::Sin(Angle));
		// Quaternion around Y-axis rotates cleanly in X-Z plane with zero Euler gimbal lock
		const FQuat LocalQuat(FVector(0.0f, 1.0f, 0.0f), -Angle);
		HeroGearSpokesHISM->AddInstance(FTransform(LocalQuat, LocalPos, FVector(0.95f, 0.35f, 0.55f)), false);
	}
	for (int32 s = 0; s < 6; ++s)
	{
		const float SpokeAngle = (UE_PI * static_cast<float>(s)) / 6.0f;
		const FQuat SpokeQuat(FVector(0.0f, 1.0f, 0.0f), -SpokeAngle);
		HeroGearSpokesHISM->AddInstance(FTransform(SpokeQuat, FVector::ZeroVector, FVector((HeroRadius * 1.9f) / 100.0f, 0.25f, 0.32f)), false);
	}

	// 4. Distribute Warm Amber Practical Lights Across the Level Span
	for (int32 i = 0; i < WarmLanterns.Num(); ++i)
	{
		UPointLightComponent* Lantern = WarmLanterns[i];
		if (!Lantern) continue;

		const float T = (static_cast<float>(i) + 0.5f) / static_cast<float>(WarmLanterns.Num());
		const float LX = FMath::Lerp(StageMinX + 350.0f, StageMaxX - 350.0f, T);
		const float LZ = StageMinZ + 550.0f + ((i % 3) * 850.0f);

		Lantern->SetWorldLocation(FVector(LX, MidgroundPipesY + 140.0f, LZ));
		Lantern->SetIntensity(LanternIntensity);
		Lantern->SetAttenuationRadius(LanternRadius);
		Lantern->SetLightColor(WarmAmberColor);
	}
}

void AChronoAtmosphereStage::AddProceduralGear(const FVector& CenterWorld, float Radius, int32 NumTeeth, float Thickness)
{
	// Disc hub facing camera (Roll = 90 tilts Z-cylinder to point along Y toward camera)
	const FQuat DiscQuat(FRotator(0.0f, 0.0f, 90.0f));
	ClockworkHubsHISM->AddInstance(
		FTransform(DiscQuat, CenterWorld, FVector((Radius * 1.65f) / 100.0f, (Radius * 1.65f) / 100.0f, Thickness / 100.0f)),
		true
	);
	ClockworkHubsHISM->AddInstance(
		FTransform(DiscQuat, CenterWorld + FVector(0.0f, 14.0f, 0.0f), FVector((Radius * 0.55f) / 100.0f, (Radius * 0.55f) / 100.0f, (Thickness * 1.5f) / 100.0f)),
		true
	);

	// Perimeter gear teeth in X-Z plane
	for (int32 i = 0; i < NumTeeth; ++i)
	{
		const float Angle = (UE_TWO_PI * static_cast<float>(i)) / static_cast<float>(NumTeeth);
		const FVector ToothPos = CenterWorld + FVector(Radius * FMath::Cos(Angle), 0.0f, Radius * FMath::Sin(Angle));
		const FQuat ToothQuat(FVector(0.0f, 1.0f, 0.0f), -Angle);
		ClockworkTeethHISM->AddInstance(
			FTransform(ToothQuat, ToothPos, FVector(0.65f, Thickness / 100.0f, 0.42f)),
			true
		);
	}
}

void AChronoAtmosphereStage::UpdateHeroGearSpin()
{
	if (!HeroGearPivot)
	{
		return;
	}

	HeroGearAngleRad = FMath::Fmod(HeroGearAngleRad + FMath::DegreesToRadians(HeroGearSpinDegPerSec) * GearSpinInterval, UE_TWO_PI);
	const FQuat SpinQuat(FVector(0.0f, 1.0f, 0.0f), HeroGearAngleRad);
	HeroGearPivot->SetRelativeRotation(SpinQuat);
}