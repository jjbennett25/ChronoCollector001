#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "ChronoEnemyCharacter.generated.h"

class UAnimationAsset;
class UBoxComponent;

UCLASS()
class CHRONOCOLLECTOR_API AChronoEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AChronoEnemyCharacter();

protected:
	virtual void BeginPlay() override;

public:
	virtual float TakeDamage(
		float DamageAmount,
		struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator,
		AActor* DamageCauser
	) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chrono|Enemy")
	TObjectPtr<UBoxComponent> PlayerContactBox;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy", meta = (ClampMin = "1.0"))
	float EnemyMaxHealth = 75.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chrono|Enemy")
	float CurrentEnemyHealth = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy", meta = (ClampMin = "0.0"))
	float ContactDamageAmount = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy", meta = (ClampMin = "0.1"))
	float ContactDamageCooldown = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy")
	int32 DefeatScorePoints = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy")
	bool bTriggerVictoryOnDefeat = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy")
	TObjectPtr<UAnimationAsset> WalkAnimationSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy", meta = (ClampMin = "50.0"))
	float PatrolWalkSpeed = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy", meta = (ClampMin = "50.0"))
	float AlertChaseSpeed = 380.0f;

	/** -90 deg aligns Meshy's animated Walking track with Actor Forward (+X Right when Actor Yaw = 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy")
	float MeshForwardYawOffset = -90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy")
	bool bEnableAutonomousPlatformPatrol = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy")
	float SightChaseRange = 1100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy")
	bool bSnapToPlayableTrackY = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chrono|Enemy")
	float TargetTrackY = -200.0f;

	UFUNCTION(BlueprintImplementableEvent, Category = "Chrono|Enemy")
	void OnEnemyDefeatedBP();

private:
	void UpdateEnemyBrainAndVisuals();
	bool HasSafeFloorAhead(float DirX) const;
	void HandleDefeat();

	UFUNCTION()
	void OnPlayerContactOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	FTimerHandle VisualTimerHandle;
	float PatrolSignX = 1.0f;
	double AlertedUntilTime = 0.0;
	double KnockbackLockUntilTime = 0.0;
	double NextAllowedContactTime = 0.0;
	bool bIsDead = false;

	static constexpr float PatrolTimerInterval = 0.02f;
};