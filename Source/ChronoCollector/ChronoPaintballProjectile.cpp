// Source/ChronoCollector/ChronoPaintballProjectile.cpp
#include "ChronoPaintballProjectile.h"
#include "Components/DecalComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

TArray<TWeakObjectPtr<UDecalComponent>> AChronoPaintballProjectile::ActiveSplatRingBuffer;

AChronoPaintballProjectile::AChronoPaintballProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(14.0f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	// CRITICAL FIX: Overlap Pawns instead of Blocking so spawning near the player capsule NEVER pushes/launches the player
	CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CollisionSphere->SetGenerateOverlapEvents(true);
	SetRootComponent(CollisionSphere);

	BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BallMesh"));
	BallMesh->SetupAttachment(CollisionSphere);
	BallMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BallMesh->SetRelativeScale3D(FVector(0.26f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		BallMesh->SetStaticMesh(SphereFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ProjMatFinder(TEXT("/Game/Materials/Projectile_Color.Projectile_Color"));
	if (ProjMatFinder.Succeeded())
	{
		ProjectileBaseMaterial = ProjMatFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SplatMatFinder(TEXT("/Game/Materials/M_Splat.M_Splat"));
	if (SplatMatFinder.Succeeded())
	{
		SplatDecalMaterial = SplatMatFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> SplatVFXFinder(TEXT("/Game/Paticles/Splat_P.Splat_P"));
	if (SplatVFXFinder.Succeeded())
	{
		SplatNiagaraSystem = SplatVFXFinder.Object;
	}

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->InitialSpeed = 2400.0f;
	ProjectileMovement->MaxSpeed = 2400.0f;
    ProjectileMovement->InitialSpeed = 2400.0f;
	ProjectileMovement->MaxSpeed = 2400.0f;
	ProjectileMovement->bInitialVelocityInLocalSpace = false; // Prevents 180-Yaw double-negation forcing shots +X!
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->ProjectileGravityScale = 0.15f;
	ProjectileMovement->bConstrainToPlane = true;
	ProjectileMovement->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));

	InitialLifeSpan = 4.0f;
}

void AChronoPaintballProjectile::InitializeShot(const FLinearColor& InColor, const FVector& ShootDirection, float PlaneY)
{
	ShotColor = InColor;

	if (AActor* OwnerActor = GetOwner())
	{
		CollisionSphere->IgnoreActorWhenMoving(OwnerActor, true);
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->SetPlaneConstraintOrigin(FVector(0.0f, PlaneY, 0.0f));
		ProjectileMovement->Velocity = ShootDirection.GetSafeNormal() * ProjectileMovement->InitialSpeed;
	}
}

void AChronoPaintballProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* OwnerActor = GetOwner())
	{
		CollisionSphere->IgnoreActorWhenMoving(OwnerActor, true);
	}

	CollisionSphere->OnComponentHit.AddDynamic(this, &AChronoPaintballProjectile::OnProjectileHit);
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AChronoPaintballProjectile::OnProjectilePawnOverlap);

	if (BallMesh && ProjectileBaseMaterial)
	{
		UMaterialInstanceDynamic* BallMID = UMaterialInstanceDynamic::Create(ProjectileBaseMaterial, this);
		if (BallMID)
		{
			BallMID->SetVectorParameterValue(TEXT("ProjColor"), ShotColor);
			BallMID->SetScalarParameterValue(TEXT("Intensity"), 3.5f);
			BallMesh->SetMaterial(0, BallMID);
		}
	}
}

void AChronoPaintballProjectile::SpawnSynchronizedVFX(const FVector& ImpactLoc, const FVector& ImpactNormal)
{
	if (SplatNiagaraSystem)
	{
		UNiagaraComponent* VFX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			SplatNiagaraSystem,
			ImpactLoc,
			ImpactNormal.Rotation(),
			FVector(1.0f),
			true,
			true
		);
		if (VFX)
		{
			VFX->SetVariableLinearColor(FName(TEXT("User.RandColor")), ShotColor);
			VFX->SetVariableLinearColor(FName(TEXT("User.SplatColor")), ShotColor);
		}
	}
}

void AChronoPaintballProjectile::OnProjectilePawnOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this || OtherActor == GetOwner() || !OtherActor->IsA<APawn>())
	{
		return;
	}

	SpawnSynchronizedVFX(GetActorLocation(), -GetVelocity().GetSafeNormal());
	UGameplayStatics::ApplyDamage(OtherActor, EnemyHitDamage, GetInstigatorController(), this, UDamageType::StaticClass());
	Destroy();
}

void AChronoPaintballProjectile::OnProjectileHit(
	UPrimitiveComponent* HitComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	FVector NormalImpulse,
	const FHitResult& Hit)
{
	if (OtherActor == GetOwner())
	{
		return;
	}

	SpawnSynchronizedVFX(Hit.ImpactPoint, Hit.ImpactNormal);

	if (SplatDecalMaterial)
	{
		UMaterialInstanceDynamic* DecalMID = UMaterialInstanceDynamic::Create(SplatDecalMaterial, GetWorld());
		if (DecalMID)
		{
			DecalMID->SetVectorParameterValue(TEXT("Color"), ShotColor);
			DecalMID->SetScalarParameterValue(TEXT("Frame"), static_cast<float>(FMath::RandRange(0, 3)));

			FRotator DecalRot = (-Hit.ImpactNormal).Rotation();
			DecalRot.Roll = FMath::FRandRange(0.0f, 360.0f);

			UDecalComponent* NewDecal = UGameplayStatics::SpawnDecalAtLocation(
				GetWorld(),
				DecalMID,
				FVector(20.0f, SplatSize, SplatSize),
				Hit.ImpactPoint,
				DecalRot,
				SplatLifeSpan
			);

			if (NewDecal)
			{
				ActiveSplatRingBuffer.RemoveAll([](const TWeakObjectPtr<UDecalComponent>& Ptr) { return !Ptr.IsValid(); });
				while (ActiveSplatRingBuffer.Num() >= MaxActiveSplats)
				{
					if (ActiveSplatRingBuffer[0].IsValid())
					{
						ActiveSplatRingBuffer[0]->DestroyComponent();
					}
					ActiveSplatRingBuffer.RemoveAt(0);
				}
				ActiveSplatRingBuffer.Add(NewDecal);
			}
		}
	}

	Destroy();
}