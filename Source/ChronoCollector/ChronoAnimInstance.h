// Source/ChronoCollector/ChronoAnimInstance.h
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ChronoAnimInstance.generated.h"

class ACharacter;
class UCharacterMovementComponent;

UCLASS()
class CHRONOCOLLECTOR_API UChronoAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "Chrono|Animation")
	float GroundSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chrono|Animation")
	float VerticalSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chrono|Animation")
	bool bIsFalling = false;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OwningCharacter;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> MovementComponent;
};