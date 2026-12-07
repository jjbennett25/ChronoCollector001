#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Stats/Stats.h"
#include "TimerManager.h"
#include "ChronoPortal.generated.h"

DECLARE_STATS_GROUP(TEXT("ChronoArtifact4"), STATGROUP_ChronoArtifact4, STATCAT_Advanced);

class UBoxComponent;
class UStaticMeshComponent;
class USceneCaptureComponent2D;
class UArrowComponent;
class UPointLightComponent;
class UTextureRenderTarget2D;
class UMaterialInterface;

UENUM(BlueprintType)
enum class EChronoPortalRole : uint8
{
	Traversal,
	StartArrivalGate,
	EndVictoryGate
};

UCLASS()
class CHRONOCOLLECTOR_API AChronoPortal : public AActor
{
	GENERATED_BODY()

public:
	AChronoPortal();

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Portal")
	TObjectPtr<UBoxComponent> PortalTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Portal")
	TObjectPtr<UStaticMeshComponent> PortalPedestalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Portal")
	TObjectPtr<UStaticMeshComponent> PortalBrassFrameMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Portal")
	TObjectPtr<UStaticMeshComponent> PortalEnergyRimMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Portal")
	TObjectPtr<UStaticMeshComponent> PortalSurfaceMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Portal")
	TObjectPtr<USceneCaptureComponent2D> PortalCapture;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Portal")
	TObjectPtr<UArrowComponent> ExitDirectionArrow;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Portal")
	TObjectPtr<UPointLightComponent> PortalBeaconLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Portal")
	EChronoPortalRole PortalRole = EChronoPortalRole::Traversal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Portal")
	TObjectPtr<AChronoPortal> LinkedPortal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Portal")
	bool bUseSecondaryRenderSlot = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Optimization", meta = (ClampMin = "300.0"))
	float MaxCaptureDistance = 2600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Optimization", meta = (ClampMin = "10.0", ClampMax = "60.0"))
	float ActiveCaptureFPS = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Portal")
	float TeleportCooldownSeconds = 0.35f;

	void ConfigurePortalPair(AChronoPortal* TargetPortal, bool bSecondarySlot);
	void ConfigureAsBookendGate(EChronoPortalRole InRole);
	void MarkActorRecentlyTeleported(AActor* TeleportedActor);

private:
	void ApplyPortalVisuals();
	void EvaluateAndCapturePortalView();

	UFUNCTION()
	void OnPortalOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> SlotRT1;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> SlotMat1;

	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> SlotRT2;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> SlotMat2;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> EmissiveGateBaseMat;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BrassFrameMat;

	TMap<TWeakObjectPtr<AActor>, double> TeleportCooldownMap;
	FTimerHandle CaptureTimerHandle;
	bool bVictoryTriggered = false;
};