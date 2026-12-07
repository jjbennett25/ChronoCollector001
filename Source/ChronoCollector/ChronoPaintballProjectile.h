// Source/ChronoCollector/ChronoPaintballProjectile.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChronoPaintballProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UMaterialInterface;
class UNiagaraSystem;
class UDecalComponent;

UCLASS()
class CHRONOCOLLECTOR_API AChronoPaintballProjectile : public AActor
{
	GENERATED_BODY()

public:
	AChronoPaintballProjectile();

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Paintball")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Paintball")
	TObjectPtr<UStaticMeshComponent> BallMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Paintball")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Paintball")
	TObjectPtr<UMaterialInterface> ProjectileBaseMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Paintball")
	TObjectPtr<UMaterialInterface> SplatDecalMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Paintball")
	TObjectPtr<UNiagaraSystem> SplatNiagaraSystem;

	UPROPERTY(BlueprintReadOnly, Category = "Chrono|Paintball")
	FLinearColor ShotColor = FLinearColor(0.0f, 0.85f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Paintball")
	float SplatSize = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Paintball")
	float SplatLifeSpan = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Paintball")
	float EnemyHitDamage = 25.0f;

	void InitializeShot(const FLinearColor& InColor, const FVector& ShootDirection, float PlaneY);

private:
	void SpawnSynchronizedVFX(const FVector& ImpactLoc, const FVector& ImpactNormal);

	UFUNCTION()
	void OnProjectileHit(
		UPrimitiveComponent* HitComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		FVector NormalImpulse,
		const FHitResult& Hit
	);

	UFUNCTION()
	void OnProjectilePawnOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	static TArray<TWeakObjectPtr<UDecalComponent>> ActiveSplatRingBuffer;
	static constexpr int32 MaxActiveSplats = 48;
};