#include "ChronoProceduralCourse.h"
#include "Components/MeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "ChronoRunManager.h"
#include "ChronoAtmosphereStage.h"
#include "ChronoBoundaryManager.h"
#include "ChronoCharacter.h"
#include "ChronoCheckpoint.h"
#include "ChronoPortal.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "UObject/ConstructorHelpers.h"

DECLARE_CYCLE_STAT(TEXT("Procedural Full-Game Generation"), STAT_ChronoProc_Generate, STATGROUP_ChronoArtifact4);

AChronoProceduralCourse::AChronoProceduralCourse()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	CourseRoot = CreateDefaultSubobject<USceneComponent>(TEXT("CourseRoot"));
	SetRootComponent(CourseRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	PlatformDeckHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("PlatformDeckHISM"));
	PlatformDeckHISM->SetupAttachment(CourseRoot);
	PlatformDeckHISM->SetCollisionProfileName(TEXT("BlockAll"));
	PlatformDeckHISM->SetCanEverAffectNavigation(true);
	if (CubeFinder.Succeeded()) PlatformDeckHISM->SetStaticMesh(CubeFinder.Object);

	BrassTrimHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("BrassTrimHISM"));
	BrassTrimHISM->SetupAttachment(CourseRoot);
	BrassTrimHISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded()) BrassTrimHISM->SetStaticMesh(CubeFinder.Object);

	StructureColumnsHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("StructureColumnsHISM"));
	StructureColumnsHISM->SetupAttachment(CourseRoot);
	StructureColumnsHISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) StructureColumnsHISM->SetStaticMesh(CylFinder.Object);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> IronMat(TEXT("/Game/Materials/M_SteampunkIron.M_SteampunkIron"));
	if (IronMat.Succeeded()) DeckMaterial = IronMat.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BrassMat(TEXT("/Game/Materials/M_SteampunkBrass.M_SteampunkBrass"));
	if (BrassMat.Succeeded()) BrassTrimMaterial = BrassMat.Object;

	static ConstructorHelpers::FClassFinder<ACharacter> EnemyFinder(TEXT("/Game/Blueprints/Enemies/BP_EnemyWander"));
	if (EnemyFinder.Succeeded()) EnemyClass = EnemyFinder.Class;

	static ConstructorHelpers::FClassFinder<AActor> PointFinder(TEXT("/Game/Interactables/PointCollect"));
	if (PointFinder.Succeeded()) PointPickupClass = PointFinder.Class;

	static ConstructorHelpers::FClassFinder<AActor> OrbFinder(TEXT("/Game/Interactables/OrbCollect"));
	if (OrbFinder.Succeeded()) OrbPickupClass = OrbFinder.Class;

	static ConstructorHelpers::FClassFinder<AActor> HealthFinder(TEXT("/Game/Interactables/HealthPickup"));
	if (HealthFinder.Succeeded()) HealthPickupClass = HealthFinder.Class;

	static ConstructorHelpers::FClassFinder<AActor> ShieldFinder(TEXT("/Game/Interactables/ShieldPickup"));
	if (ShieldFinder.Succeeded()) ShieldPickupClass = ShieldFinder.Class;

	static ConstructorHelpers::FClassFinder<AChronoCheckpoint> CheckpointFinder(TEXT("/Game/Assets/BP_Gramophone"));
	if (CheckpointFinder.Succeeded()) CheckpointClass = CheckpointFinder.Class;
}

void AChronoProceduralCourse::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	GenerateValidatedCourse();
}

void AChronoProceduralCourse::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UChronoSessionSubsystem* Session = GI->GetSubsystem<UChronoSessionSubsystem>())
		{
			CourseSeed = Session->ResolveSeedForNextRun(bRandomizeSeedEveryRun, CourseSeed);
		}
	}

	GenerateValidatedCourse();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 1. Spawn or resize Bounds + Kill Floor + Atmosphere + Fallback Lighting
	EnsureEnvironmentAndBounds();

	// 2. Teleport player onto the Start Deck right in front of the Beginning Portal with pure 2.5D camera
	AlignPlayerToCourseStart();
	World->GetTimerManager().SetTimerForNextTick(this, &AChronoProceduralCourse::AlignPlayerToCourseStart);

	// 3. Spawn Beginning Arrival Portal, Extreme Horizontal/Vertical Traversal Portal Pairs & End Goal Victory Portal
	FActorSpawnParameters AlwaysParams;
	AlwaysParams.Owner = this;
	AlwaysParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AChronoPortal* StartGate = World->SpawnActor<AChronoPortal>(AChronoPortal::StaticClass(), StartArrivalPortalXf, AlwaysParams))
	{
		StartGate->ConfigureAsBookendGate(EChronoPortalRole::StartArrivalGate);
		SpawnedRuntimeActors.Add(StartGate);
	}

	if (AChronoPortal* EndGate = World->SpawnActor<AChronoPortal>(AChronoPortal::StaticClass(), EndVictoryPortalXf, AlwaysParams))
	{
		EndGate->ConfigureAsBookendGate(EChronoPortalRole::EndVictoryGate);
		SpawnedRuntimeActors.Add(EndGate);
	}

	for (const FProceduralPortalPairSpec& Pair : ExtremePortalPairs)
	{
		AChronoPortal* EntryP = World->SpawnActor<AChronoPortal>(AChronoPortal::StaticClass(), Pair.EntryXf, AlwaysParams);
		AChronoPortal* ExitP = World->SpawnActor<AChronoPortal>(AChronoPortal::StaticClass(), Pair.ExitXf, AlwaysParams);
		if (EntryP && ExitP)
		{
			EntryP->ConfigurePortalPair(ExitP, false);
			ExitP->ConfigurePortalPair(EntryP, true);
			SpawnedRuntimeActors.Add(EntryP);
			SpawnedRuntimeActors.Add(ExitP);
		}
	}

	// 4. Spawn Enemies, Orbs, Points, Health, Shields & Gramophone Checkpoints
	FActorSpawnParameters GameplayParams;
	GameplayParams.Owner = this;
	GameplayParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	auto SpawnBatch = [&](UClass* Cls, const TArray<FVector>& Locations, bool bStripPhysicalCollision)
	{
		if (!Cls) return;
		for (const FVector& Loc : Locations)
		{
			AActor* A = World->SpawnActor<AActor>(Cls, FTransform(FRotator::ZeroRotator, Loc), GameplayParams);
			if (!A) continue;

			if (bStripPhysicalCollision)
			{
				TArray<UPrimitiveComponent*> PrimComps;
				A->GetComponents<UPrimitiveComponent>(PrimComps);
				for (UPrimitiveComponent* Prim : PrimComps)
				{
					if (!Prim) continue;
					if (Prim->IsA<UMeshComponent>())
					{
						// Visual pickup mesh gets ZERO physical collision
						Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
						Prim->SetCanEverAffectNavigation(false);
					}
					else
					{
						// Trigger volume becomes pure overlap (zero momentum loss, doesn't block paintballs or camera)
						Prim->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
						Prim->SetCollisionResponseToAllChannels(ECR_Ignore);
						Prim->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
						Prim->SetGenerateOverlapEvents(true);
						Prim->SetCanEverAffectNavigation(false);
					}
				}
			}

			SpawnedRuntimeActors.Add(A);
		}
	};

	SpawnBatch(EnemyClass, EnemySpawnPoints, false);
	SpawnBatch(PointPickupClass, PointSpawnPoints, true);
	SpawnBatch(OrbPickupClass, OrbSpawnPoints, true);
	SpawnBatch(HealthPickupClass, HealthSpawnPoints, true);
	SpawnBatch(ShieldPickupClass, ShieldSpawnPoints, true);

	if (CheckpointClass)
	{
		for (const FProceduralCheckpointMarker& Marker : CheckpointMarkers)
		{
			FTransform GramXf(FRotator::ZeroRotator, Marker.Location + FVector(0.0f, -180.0f, 0.0f), FVector(20.0f));
			if (AChronoCheckpoint* CP = World->SpawnActor<AChronoCheckpoint>(CheckpointClass, GramXf, AlwaysParams))
			{
				CP->CheckpointOrder = Marker.Order;
				CP->TriggerLaneOffset = FVector(0.0f, 180.0f, 0.0f);
				SpawnedRuntimeActors.Add(CP);
			}
		}
	}
}

void AChronoProceduralCourse::AlignPlayerToCourseStart()
{
	if (AChronoCharacter* Player = Cast<AChronoCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Player->TeleportToProceduralStart(PlayerStartSpawnLoc, TrackY);
	}
}

void AChronoProceduralCourse::EnsureEnvironmentAndBounds()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters EnvParams;
	EnvParams.Owner = this;
	EnvParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 1. Bounds & Kill Floor (auto-spawns if deleted from level!)
	AChronoBoundaryManager* BoundsMgr = Cast<AChronoBoundaryManager>(UGameplayStatics::GetActorOfClass(World, AChronoBoundaryManager::StaticClass()));
	if (!BoundsMgr)
	{
		BoundsMgr = World->SpawnActor<AChronoBoundaryManager>(AChronoBoundaryManager::StaticClass(), FTransform::Identity, EnvParams);
		if (BoundsMgr) SpawnedRuntimeActors.Add(BoundsMgr);
	}
	if (BoundsMgr)
	{
		BoundsMgr->ConfigureBounds(
			GeneratedMinX - 550.0f,
			GeneratedMaxX + 750.0f,
			GeneratedMinZ - 600.0f,
			GeneratedMaxZ + 1200.0f,
			TrackY
		);
	}

	// 2. Steampunk Pipes, Clockwork Gears & Practical Lights across full generated span
	AChronoAtmosphereStage* Stage = Cast<AChronoAtmosphereStage>(UGameplayStatics::GetActorOfClass(World, AChronoAtmosphereStage::StaticClass()));
	if (!Stage)
	{
		Stage = World->SpawnActor<AChronoAtmosphereStage>(AChronoAtmosphereStage::StaticClass(), FTransform::Identity, EnvParams);
		if (Stage) SpawnedRuntimeActors.Add(Stage);
	}
	if (Stage)
	{
		Stage->StageSeed = CourseSeed ^ 0x1889;
		Stage->StageMinX = GeneratedMinX - 400.0f;
		Stage->StageMaxX = GeneratedMaxX + 500.0f;
		Stage->StageMinZ = GeneratedMinZ - 500.0f;
		Stage->StageMaxZ = GeneratedMaxZ + 900.0f;
		Stage->MidgroundPipesY = TrackY - 300.0f;
		Stage->DeepClockworkY = TrackY - 540.0f;
		if (BrassTrimMaterial) Stage->BrassMaterial = BrassTrimMaterial;
		if (DeckMaterial) Stage->DarkIronMaterial = DeckMaterial;
		Stage->RebuildStage();
	}

	// 3. Fallback Steampunk Moonlight, SkyLight & Volumetric Teal Fog if deleted from map
	if (!UGameplayStatics::GetActorOfClass(World, ADirectionalLight::StaticClass()))
	{
		if (ADirectionalLight* Dir = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FTransform(FRotator(-45.0f, -65.0f, 0.0f), FVector::ZeroVector), EnvParams))
		{
			if (UDirectionalLightComponent* DLC = Cast<UDirectionalLightComponent>(Dir->GetLightComponent()))
			{
				DLC->SetMobility(EComponentMobility::Movable);
				DLC->SetIntensity(2.5f);
				DLC->SetLightColor(FLinearColor(0.28f, 0.48f, 1.0f));
			}
			SpawnedRuntimeActors.Add(Dir);
		}
	}

	if (!UGameplayStatics::GetActorOfClass(World, ASkyLight::StaticClass()))
	{
		if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FTransform::Identity, EnvParams))
		{
			if (USkyLightComponent* SLC = Sky->GetLightComponent())
			{
				SLC->SetMobility(EComponentMobility::Movable);
				SLC->bRealTimeCapture = true;
				SLC->SetIntensity(0.95f);
				SLC->RecaptureSky();
			}
			SpawnedRuntimeActors.Add(Sky);
		}
	}

	if (!UGameplayStatics::GetActorOfClass(World, AExponentialHeightFog::StaticClass()))
	{
		if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(AExponentialHeightFog::StaticClass(), FTransform::Identity, EnvParams))
		{
			if (UExponentialHeightFogComponent* FC = Fog->GetComponent())
			{
				FC->SetFogDensity(0.03f);
				FC->SetFogInscatteringColor(FLinearColor(0.008f, 0.02f, 0.035f));
				FC->SetVolumetricFog(true);
			}
			SpawnedRuntimeActors.Add(Fog);
		}
	}
}

void AChronoProceduralCourse::AddPlatform(float CenterX, float TopZ, float LengthX, float ThickZ)
{
	const float DepthY = 230.0f;
	const FVector DeckCenter(CenterX, TrackY, TopZ - (ThickZ * 0.5f));

	PlatformDeckHISM->AddInstance(
		FTransform(FRotator::ZeroRotator, DeckCenter, FVector(LengthX / 100.0f, DepthY / 100.0f, ThickZ / 100.0f)),
		true
	);

	BrassTrimHISM->AddInstance(
		FTransform(FRotator::ZeroRotator, DeckCenter + FVector(0.0f, DepthY * 0.51f, 4.0f), FVector((LengthX + 10.0f) / 100.0f, 0.14f, (ThickZ * 0.42f) / 100.0f)),
		true
	);

	StructureColumnsHISM->AddInstance(
		FTransform(FRotator::ZeroRotator, DeckCenter - FVector(0.0f, 35.0f, ThickZ * 0.5f + 70.0f), FVector(0.32f, 0.32f, 1.4f)),
		true
	);

	GeneratedMinX = FMath::Min(GeneratedMinX, CenterX - LengthX * 0.5f);
	GeneratedMaxX = FMath::Max(GeneratedMaxX, CenterX + LengthX * 0.5f);
	GeneratedMinZ = FMath::Min(GeneratedMinZ, TopZ - ThickZ);
	GeneratedMaxZ = FMath::Max(GeneratedMaxZ, TopZ);
}

void AChronoProceduralCourse::AddFrameArch(float CenterX, float BaseTopZ, float WidthX, float HeightZ)
{
	const float ArchY = TrackY - 95.0f;
	const float HalfW = WidthX * 0.46f;
	const float MidZ = BaseTopZ + HeightZ * 0.5f;

	StructureColumnsHISM->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX - HalfW, ArchY, MidZ), FVector(0.36f, 0.36f, HeightZ / 100.0f)), true);
	StructureColumnsHISM->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX + HalfW, ArchY, MidZ), FVector(0.36f, 0.36f, HeightZ / 100.0f)), true);
	BrassTrimHISM->AddInstance(FTransform(FRotator::ZeroRotator, FVector(CenterX, ArchY, BaseTopZ + HeightZ), FVector((WidthX + 30.0f) / 100.0f, 0.45f, 0.32f)), true);

	GeneratedMaxZ = FMath::Max(GeneratedMaxZ, BaseTopZ + HeightZ);
}

void AChronoProceduralCourse::AddJumpCoinArc(float StartX, float StartZ, float EndX, float EndZ, int32 NumCoins)
{
	for (int32 c = 1; c <= NumCoins; ++c)
	{
		const float T = static_cast<float>(c) / static_cast<float>(NumCoins + 1);
		const float X = FMath::Lerp(StartX, EndX, T);
		const float Z = FMath::Lerp(StartZ, EndZ, T) + (4.0f * 135.0f * T * (1.0f - T)) + 60.0f;
		PointSpawnPoints.Add(FVector(X, TrackY, Z));
	}
}

void AChronoProceduralCourse::BuildZone_SprintSteppingStones(FRandomStream& Stream, float& CursorX, float& CursorZ)
{
	const int32 Steps = Stream.RandRange(4, 6);
	for (int32 i = 0; i < Steps; ++i)
	{
		const float PrevEdgeX = CursorX;
		const float PrevZ = CursorZ;

		const float Gap = Stream.FRandRange(220.0f, 400.0f);
		const float Len = Stream.FRandRange(240.0f, 360.0f);
		const float DeltaZ = Stream.FRandRange(-120.0f, 160.0f);

		CursorZ += DeltaZ;
		const float CenterX = PrevEdgeX + Gap + Len * 0.5f;
		AddPlatform(CenterX, CursorZ, Len);
		AddJumpCoinArc(PrevEdgeX, PrevZ, CenterX - Len * 0.5f, CursorZ, 3);

		CursorX = CenterX + Len * 0.5f;
	}
}

void AChronoProceduralCourse::BuildZone_SplitRiskRewardFork(FRandomStream& Stream, float& CursorX, float& CursorZ)
{
	const float ForkStartX = CursorX;
	const float ForkBaseZ = CursorZ;

	float HighX = ForkStartX;
	float HighZ = ForkBaseZ + 170.0f;
	for (int32 i = 0; i < 3; ++i)
	{
		const float PrevX = HighX;
		const float PrevZ = (i == 0) ? ForkBaseZ : HighZ;
		const float Gap = Stream.FRandRange(230.0f, 340.0f);
		const float Len = 220.0f;
		HighZ += (i == 0) ? 0.0f : Stream.FRandRange(40.0f, 125.0f);

		const float CX = PrevX + Gap + Len * 0.5f;
		AddPlatform(CX, HighZ, Len, 32.0f);
		AddJumpCoinArc(PrevX, PrevZ, CX - Len * 0.5f, HighZ, 2);

		if (i == 2)
		{
			OrbSpawnPoints.Add(FVector(CX, TrackY, HighZ + 75.0f));
		}
		HighX = CX + Len * 0.5f;
	}

	float LowX = ForkStartX;
	float LowZ = ForkBaseZ - 110.0f;
	for (int32 i = 0; i < 2; ++i)
	{
		const float Gap = 200.0f;
		const float Len = 540.0f;
		const float CX = LowX + Gap + Len * 0.5f;
		AddPlatform(CX, LowZ, Len, 48.0f);

		if (i == 0)
		{
			EnemySpawnPoints.Add(FVector(CX, TrackY, LowZ + 95.0f));
		}
		else
		{
			HealthSpawnPoints.Add(FVector(CX + 120.0f, TrackY, LowZ + 65.0f));
		}
		LowX = CX + Len * 0.5f;
	}

	CursorX = FMath::Max(HighX, LowX) + 230.0f;
	CursorZ = ForkBaseZ + 35.0f;
	AddPlatform(CursorX + 210.0f, CursorZ, 420.0f);
	CursorX += 420.0f;
}

void AChronoProceduralCourse::BuildZone_VerticalSwitchbackTower(FRandomStream& Stream, float& CursorX, float& CursorZ)
{
	const float TowerCenterX = CursorX + 360.0f;
	AddPlatform(TowerCenterX, CursorZ, 520.0f, 50.0f);

	const int32 Tiers = Stream.RandRange(4, 5);
	const float TotalHeight = Tiers * 185.0f + 220.0f;
	AddFrameArch(TowerCenterX, CursorZ, 780.0f, TotalHeight);

	float TierZ = CursorZ;
	for (int32 t = 0; t < Tiers; ++t)
	{
		TierZ += 180.0f;
		const float SideSign = (t % 2 == 0) ? 1.0f : -1.0f;
		const float LedgeX = TowerCenterX + (SideSign * 220.0f);
		AddPlatform(LedgeX, TierZ, 220.0f, 34.0f);
		PointSpawnPoints.Add(FVector(LedgeX, TrackY, TierZ + 65.0f));
	}

	const float SummitZ = TierZ + 145.0f;
	const float SummitCenterX = TowerCenterX + 520.0f;
	AddPlatform(SummitCenterX, SummitZ, 480.0f, 46.0f);
	OrbSpawnPoints.Add(FVector(SummitCenterX - 110.0f, TrackY, SummitZ + 80.0f));
	ShieldSpawnPoints.Add(FVector(SummitCenterX + 80.0f, TrackY, SummitZ + 65.0f));

	CursorX = SummitCenterX + 240.0f;
	CursorZ = SummitZ;
}

void AChronoProceduralCourse::BuildZone_CanyonPlungeAndClimb(FRandomStream& Stream, float& CursorX, float& CursorZ)
{
	const float PlungeX = CursorX + 250.0f;
	const float TrenchZ = CursorZ - 380.0f;

	for (int32 d = 0; d < 3; ++d)
	{
		PointSpawnPoints.Add(FVector(PlungeX, TrackY, CursorZ - (d * 110.0f)));
	}

	const float ArenaLen = 820.0f;
	const float ArenaCenterX = PlungeX + ArenaLen * 0.35f;
	AddPlatform(ArenaCenterX, TrenchZ, ArenaLen, 55.0f);
	EnemySpawnPoints.Add(FVector(ArenaCenterX + 120.0f, TrackY, TrenchZ + 95.0f));

	float StepEdgeX = ArenaCenterX + ArenaLen * 0.5f;
	float StepZ = TrenchZ;
	for (int32 s = 0; s < 4; ++s)
	{
		StepZ += 145.0f;
		const float StepCenter = StepEdgeX + 160.0f + 115.0f;
		AddPlatform(StepCenter, StepZ, 230.0f, 38.0f);
		PointSpawnPoints.Add(FVector(StepCenter, TrackY, StepZ + 60.0f));
		StepEdgeX = StepCenter + 115.0f;
	}

	CursorX = StepEdgeX;
	CursorZ = StepZ;
}

void AChronoProceduralCourse::BuildZone_CombatGauntletBridge(FRandomStream& Stream, float& CursorX, float& CursorZ)
{
	const float Gap = 230.0f;
	const float BridgeLen = Stream.FRandRange(920.0f, 1180.0f);
	const float BridgeCenterX = CursorX + Gap + BridgeLen * 0.5f;

	AddPlatform(BridgeCenterX, CursorZ, BridgeLen, 52.0f);
	AddFrameArch(BridgeCenterX - BridgeLen * 0.28f, CursorZ, 380.0f, 380.0f);
	AddFrameArch(BridgeCenterX + BridgeLen * 0.28f, CursorZ, 380.0f, 380.0f);

	AddPlatform(BridgeCenterX, CursorZ + 195.0f, 340.0f, 30.0f);
	OrbSpawnPoints.Add(FVector(BridgeCenterX, TrackY, CursorZ + 275.0f));

	EnemySpawnPoints.Add(FVector(BridgeCenterX - 230.0f, TrackY, CursorZ + 95.0f));
	EnemySpawnPoints.Add(FVector(BridgeCenterX + 230.0f, TrackY, CursorZ + 95.0f));
	ShieldSpawnPoints.Add(FVector(BridgeCenterX + BridgeLen * 0.40f, TrackY, CursorZ + 65.0f));

	CursorX = BridgeCenterX + BridgeLen * 0.5f;
}

void AChronoProceduralCourse::BuildExtremeHorizontalPortalChasm(FRandomStream& Stream, float& CursorX, float& CursorZ)
{
	// Extreme Horizontal Chasm (1250+ cm gap with barrier wall -> requires Portal!)
	const float EntryLen = 420.0f;
	const float EntryCX = CursorX + 200.0f + EntryLen * 0.5f;
	AddPlatform(EntryCX, CursorZ, EntryLen, 48.0f);

	PlatformDeckHISM->AddInstance(
		FTransform(FRotator::ZeroRotator, FVector(EntryCX + EntryLen * 0.5f + 160.0f, TrackY, CursorZ + 240.0f), FVector(0.65f, 2.3f, 5.5f)),
		true
	);

	const float ExtremeGapX = Stream.FRandRange(1150.0f, 1450.0f);
	const float ExitLen = 460.0f;
	const float ExitCX = EntryCX + ExtremeGapX;
	AddPlatform(ExitCX, CursorZ + 80.0f, ExitLen, 48.0f);

	FProceduralPortalPairSpec Pair;
	Pair.EntryXf = FTransform(FRotator(0.0f, 125.0f, 0.0f), FVector(EntryCX + 90.0f, TrackY, CursorZ + 138.0f));
	Pair.ExitXf = FTransform(FRotator(0.0f, 55.0f, 0.0f), FVector(ExitCX - 110.0f, TrackY, CursorZ + 218.0f));
	ExtremePortalPairs.Add(Pair);

	CursorX = ExitCX + ExitLen * 0.5f;
	CursorZ += 80.0f;
}

void AChronoProceduralCourse::BuildExtremeVerticalPortalCliff(FRandomStream& Stream, float& CursorX, float& CursorZ)
{
	// Extreme Vertical Cliff (+820 to +1050 cm sheer vertical ascent -> requires Portal!)
	const float BaseLen = 420.0f;
	const float BaseCX = CursorX + 200.0f + BaseLen * 0.5f;
	AddPlatform(BaseCX, CursorZ, BaseLen, 48.0f);

	const float ExtremeClimbZ = Stream.FRandRange(820.0f, 1050.0f);
	const float CliffTopZ = CursorZ + ExtremeClimbZ;
	const float UpperLen = 480.0f;
	const float UpperCX = BaseCX + 380.0f;

	// Sheer cliff wall visually emphasizing the vertical warp
	PlatformDeckHISM->AddInstance(
		FTransform(FRotator::ZeroRotator, FVector(BaseCX + BaseLen * 0.5f + 90.0f, TrackY, CursorZ + ExtremeClimbZ * 0.5f), FVector(0.75f, 2.3f, ExtremeClimbZ / 100.0f)),
		true
	);
	AddPlatform(UpperCX, CliffTopZ, UpperLen, 50.0f);
	OrbSpawnPoints.Add(FVector(UpperCX + 120.0f, TrackY, CliffTopZ + 80.0f));

	FProceduralPortalPairSpec Pair;
	Pair.EntryXf = FTransform(FRotator(0.0f, 125.0f, 0.0f), FVector(BaseCX + 90.0f, TrackY, CursorZ + 138.0f));
	Pair.ExitXf = FTransform(FRotator(0.0f, 55.0f, 0.0f), FVector(UpperCX - 130.0f, TrackY, CliffTopZ + 138.0f));
	ExtremePortalPairs.Add(Pair);

	CursorX = UpperCX + UpperLen * 0.5f;
	CursorZ = CliffTopZ;
}

void AChronoProceduralCourse::GenerateValidatedCourse()
{
	SCOPE_CYCLE_COUNTER(STAT_ChronoProc_Generate);
	TRACE_CPUPROFILER_EVENT_SCOPE(AChronoProceduralCourse::GenerateValidatedCourse);

	PlatformDeckHISM->ClearInstances();
	BrassTrimHISM->ClearInstances();
	StructureColumnsHISM->ClearInstances();

	ExtremePortalPairs.Reset();
	EnemySpawnPoints.Reset();
	PointSpawnPoints.Reset();
	OrbSpawnPoints.Reset();
	HealthSpawnPoints.Reset();
	ShieldSpawnPoints.Reset();
	CheckpointMarkers.Reset();

	if (DeckMaterial)
	{
		PlatformDeckHISM->SetMaterial(0, DeckMaterial);
		StructureColumnsHISM->SetMaterial(0, DeckMaterial);
	}
	if (BrassTrimMaterial)
	{
		BrassTrimHISM->SetMaterial(0, BrassTrimMaterial);
	}

	FRandomStream Stream(CourseSeed);
	const FVector StartOrigin = GetActorLocation();

	GeneratedMinX = StartOrigin.X;
	GeneratedMaxX = StartOrigin.X;
	GeneratedMinZ = StartOrigin.Z;
	GeneratedMaxZ = StartOrigin.Z;

	// 1. Opening Arrival Platform + Beginning Portal + Player Spawn Pad
	float CursorX = StartOrigin.X;
	float CursorZ = StartOrigin.Z;
	const float StartDeckLen = 620.0f;
	const float StartDeckCX = CursorX + StartDeckLen * 0.5f;
	AddPlatform(StartDeckCX, CursorZ, StartDeckLen, 55.0f);
	AddFrameArch(StartDeckCX - 160.0f, CursorZ, 340.0f, 360.0f);

	StartArrivalPortalXf = FTransform(FRotator(0.0f, 55.0f, 0.0f), FVector(StartDeckCX - 180.0f, TrackY, CursorZ + 138.0f));
	PlayerStartSpawnLoc = FVector(StartDeckCX + 30.0f, TrackY, CursorZ + 110.0f);
	CursorX += StartDeckLen;

	// 2. Chain Shuffled Macro-Zones + Guaranteed Extreme Horizontal & Extreme Vertical Portal Transitions
	const int32 HorizPortalZone = FMath::Max(1, NumZones / 3);
	const int32 VertPortalZone = FMath::Max(HorizPortalZone + 1, (NumZones * 2) / 3);

	int32 PrevArchetype = -1;
	int32 NextCheckpointOrder = 1;

	for (int32 z = 0; z < NumZones; ++z)
	{
		if (z == HorizPortalZone)
		{
			BuildExtremeHorizontalPortalChasm(Stream, CursorX, CursorZ);
		}
		else if (z == VertPortalZone)
		{
			BuildExtremeVerticalPortalCliff(Stream, CursorX, CursorZ);
		}

		int32 Chosen = Stream.RandRange(0, 4);
		if (Chosen == PrevArchetype)
		{
			Chosen = (Chosen + Stream.RandRange(1, 4)) % 5;
		}
		PrevArchetype = Chosen;

		switch (static_cast<EChronoZoneArchetype>(Chosen))
		{
		case EChronoZoneArchetype::SprintSteppingStones:
			BuildZone_SprintSteppingStones(Stream, CursorX, CursorZ);
			break;
		case EChronoZoneArchetype::SplitRiskRewardFork:
			BuildZone_SplitRiskRewardFork(Stream, CursorX, CursorZ);
			break;
		case EChronoZoneArchetype::VerticalSwitchbackTower:
			BuildZone_VerticalSwitchbackTower(Stream, CursorX, CursorZ);
			break;
		case EChronoZoneArchetype::CanyonPlungeAndClimb:
			BuildZone_CanyonPlungeAndClimb(Stream, CursorX, CursorZ);
			break;
		case EChronoZoneArchetype::CombatGauntletBridge:
			BuildZone_CombatGauntletBridge(Stream, CursorX, CursorZ);
			break;
		}

		if ((z % 2 == 1) && z < NumZones - 1)
		{
			const float RestCX = CursorX + 210.0f + 220.0f;
			AddPlatform(RestCX, CursorZ, 440.0f, 50.0f);
			CheckpointMarkers.Add({ FVector(RestCX, TrackY, CursorZ), NextCheckpointOrder++ });
			HealthSpawnPoints.Add(FVector(RestCX + 120.0f, TrackY, CursorZ + 65.0f));
			CursorX = RestCX + 220.0f;
		}
	}

	// 3. Finale Extraction Platform + End Goal Victory Portal
	const float GoalLen = 740.0f;
	const float GoalCX = CursorX + 240.0f + GoalLen * 0.5f;
	AddPlatform(GoalCX, CursorZ + 90.0f, GoalLen, 60.0f);
	AddFrameArch(GoalCX + 120.0f, CursorZ + 90.0f, 420.0f, 420.0f);

	OrbSpawnPoints.Add(FVector(GoalCX - 160.0f, TrackY, CursorZ + 170.0f));
	OrbSpawnPoints.Add(FVector(GoalCX - 40.0f, TrackY, CursorZ + 170.0f));

	EndVictoryPortalXf = FTransform(FRotator(0.0f, 125.0f, 0.0f), FVector(GoalCX + 160.0f, TrackY, CursorZ + 228.0f));
}