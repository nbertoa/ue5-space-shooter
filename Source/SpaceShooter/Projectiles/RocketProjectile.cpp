#include "Projectiles/RocketProjectile.h"

#include "Enemies/BaseEnemy.h"
#include "Utils/DebugHelper.h"
#include "Components/BoxComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"

ARocketProjectile::ARocketProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	// HomingBox is attached to the root (BoxCollision from ABaseProjectile).
	// Its large extent ensures the rocket detects enemies early and has room to steer.
	HomingBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HomingBox"));
	HomingBox->SetupAttachment(GetRootComponent());
	HomingBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HomingBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Overlap);
	HomingBox->SetBoxExtent(FVector(1000.0f, 1500.0f, 1500.0f));
}

void ARocketProjectile::BeginPlay()
{
	Super::BeginPlay();

	HomingBox->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnHomingBoxCollisionBeginOverlap);
}

void ARocketProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsHoming())
	{
		UpdateHomingVelocity();
	}
}

// ─── Homing ───────────────────────────────────────────────────────────────────

#pragma region Homing

void ARocketProjectile::OnHomingBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                                          AActor* OtherActor,
                                                          UPrimitiveComponent* OtherComp,
                                                          int32 OtherBodyIndex,
                                                          bool bFromSweep,
                                                          const FHitResult& SweepResult)
{
	// Lock on only once — ignore subsequent overlaps once a target is acquired.
	if (IsHoming())
	{
		return;
	}

	ABaseEnemy* Enemy = Cast<ABaseEnemy>(OtherActor);
	if (IsValid(Enemy))
	{
		HomingEnemy = Enemy;

		UE_LOG(LogSpaceShooter, Log,
		       TEXT("ARocketProjectile [%s]: Locked onto enemy %s."),
		       *GetName(), *Enemy->GetName());
	}
}

#pragma endregion Homing

// ─── Velocity ─────────────────────────────────────────────────────────────────

#pragma region Velocity

void ARocketProjectile::UpdateHomingVelocity()
{
	check(IsHoming());

	// Guard: the enemy could have been destroyed between the lock-on and this frame.
	if (!IsValid(HomingEnemy))
	{
		HomingEnemy = nullptr;
		return;
	}

	const FVector ToEnemy = HomingEnemy->GetActorLocation() - GetActorLocation();
	const FVector TargetVelocity = ToEnemy.GetSafeNormal() * HomingSpeed;

	// Lerp factor 0.1 produces a smooth curved arc; a value of 1.0 would snap instantly.
	ProjectileMovement->Velocity = FMath::Lerp(ProjectileMovement->Velocity, TargetVelocity, 0.1f);
}

#pragma endregion Velocity
