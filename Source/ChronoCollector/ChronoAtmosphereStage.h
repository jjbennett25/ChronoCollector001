#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "ChronoAtmosphereStage.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UPointLightComponent;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class CHRONOCOLLECTOR_API AChronoAtmosphereStage : public AActor
{
	GENERATED_BODY()

public:
	AChronoAtmosphereStage();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<USceneComponent> StageRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> GirdersHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> SteamPipesHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ClockworkTeethHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> ClockworkHubsHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<USceneComponent> HeroGearPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> HeroGearSpokesHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Components")
	TArray<TObjectPtr<UPointLightComponent>> WarmLanterns;

	// --- Assign M_SteampunkBrass and M_SteampunkIron Here ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Materials")
	TObjectPtr<UMaterialInterface> BrassMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Materials")
	TObjectPtr<UMaterialInterface> DarkIronMaterial;

	// --- Stage Span (Matched to FinalPrototypeLevel: X [-3950, +3950], Front of Y=-900 Wall) ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Layout")
	int32 StageSeed = 1889;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Layout")
	float StageMinX = -3950.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Layout")
	float StageMaxX = 3950.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Layout")
	float StageMinZ = -350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Layout")
	float StageMaxZ = 3500.0f;

	/** Sits behind Y=-200 platforms and in front of Y=-900 rear wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Layout")
	float MidgroundPipesY = -500.0f;

	/** Deep clockwork silhouette plane (in front of Y=-900 rear wall). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Layout")
	float DeepClockworkY = -740.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Layout", meta = (ClampMin = "300.0"))
	float ColumnSpacingX = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Lighting")
	FLinearColor WarmAmberColor = FLinearColor(1.0f, 0.52f, 0.14f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Lighting")
	float LanternIntensity = 4500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Lighting")
	float LanternRadius = 1350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|ClockworkMotion")
	float HeroGearSpinDegPerSec = 10.0f;

	UFUNCTION(BlueprintCallable, Category = "Chrono|Layout")
	void RebuildStage();

private:
	void AddProceduralGear(const FVector& CenterWorld, float Radius, int32 NumTeeth, float Thickness);
	void UpdateHeroGearSpin();

	FTimerHandle HeroGearTimerHandle;
	float HeroGearAngleRad = 0.0f;

	static constexpr int32 NumLanternLights = 10;
	static constexpr float GearSpinInterval = 0.033f;
};