#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChronoProceduralCourse.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class AChronoPortal;
class AChronoCheckpoint;
class ACharacter;

UENUM(BlueprintType)
enum class EChronoZoneArchetype : uint8
{
	SprintSteppingStones,
	SplitRiskRewardFork,
	VerticalSwitchbackTower,
	CanyonPlungeAndClimb,
	CombatGauntletBridge
};

struct FProceduralCheckpointMarker
{
	FVector Location = FVector::ZeroVector;
	int32 Order = 0;
};

struct FProceduralPortalPairSpec
{
	FTransform EntryXf;
	FTransform ExitXf;
};

UCLASS()
class CHRONOCOLLECTOR_API AChronoProceduralCourse : public AActor
{
	GENERATED_BODY()

public:
	AChronoProceduralCourse();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Procedural")
	TObjectPtr<USceneComponent> CourseRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Procedural")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> PlatformDeckHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Procedural")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> BrassTrimHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Procedural")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> StructureColumnsHISM;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Materials")
	TObjectPtr<UMaterialInterface> DeckMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Materials")
	TObjectPtr<UMaterialInterface> BrassTrimMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Spawners")
	TSubclassOf<ACharacter> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Spawners")
	TSubclassOf<AActor> PointPickupClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Spawners")
	TSubclassOf<AActor> OrbPickupClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Spawners")
	TSubclassOf<AActor> HealthPickupClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Spawners")
	TSubclassOf<AActor> ShieldPickupClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Spawners")
	TSubclassOf<AChronoCheckpoint> CheckpointClass;

	/** Generates a brand-new randomized level every single time the player clicks Start/Play! */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Procedural")
	bool bRandomizeSeedEveryRun = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Procedural")
	int32 CourseSeed = 4950;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Procedural", meta = (ClampMin = "4", ClampMax = "16"))
	int32 NumZones = 7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Procedural")
	float TrackY = -200.0f;

	UFUNCTION(BlueprintCallable, Category = "Chrono|Procedural")
	void GenerateValidatedCourse();

private:
	void AlignPlayerToCourseStart();
	void EnsureEnvironmentAndBounds();

	void AddPlatform(float CenterX, float TopZ, float LengthX, float ThickZ = 42.0f);
	void AddFrameArch(float CenterX, float BaseTopZ, float WidthX, float HeightZ);
	void AddJumpCoinArc(float StartX, float StartZ, float EndX, float EndZ, int32 NumCoins = 3);

	void BuildZone_SprintSteppingStones(FRandomStream& Stream, float& CursorX, float& CursorZ);
	void BuildZone_SplitRiskRewardFork(FRandomStream& Stream, float& CursorX, float& CursorZ);
	void BuildZone_VerticalSwitchbackTower(FRandomStream& Stream, float& CursorX, float& CursorZ);
	void BuildZone_CanyonPlungeAndClimb(FRandomStream& Stream, float& CursorX, float& CursorZ);
	void BuildZone_CombatGauntletBridge(FRandomStream& Stream, float& CursorX, float& CursorZ);

	void BuildExtremeHorizontalPortalChasm(FRandomStream& Stream, float& CursorX, float& CursorZ);
	void BuildExtremeVerticalPortalCliff(FRandomStream& Stream, float& CursorX, float& CursorZ);

	FVector PlayerStartSpawnLoc = FVector::ZeroVector;
	FTransform StartArrivalPortalXf;
	FTransform EndVictoryPortalXf;
	TArray<FProceduralPortalPairSpec> ExtremePortalPairs;

	TArray<FVector> EnemySpawnPoints;
	TArray<FVector> PointSpawnPoints;
	TArray<FVector> OrbSpawnPoints;
	TArray<FVector> HealthSpawnPoints;
	TArray<FVector> ShieldSpawnPoints;
	TArray<FProceduralCheckpointMarker> CheckpointMarkers;

	float GeneratedMinX = 0.0f;
	float GeneratedMaxX = 0.0f;
	float GeneratedMinZ = 0.0f;
	float GeneratedMaxZ = 0.0f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> SpawnedRuntimeActors;
};