#include "Enemies/BaseEnemy.h"

#include "Components/HealthComponent.h"
#include "Components/PickupHandlerComponent.h"
#include "Components/ProjectileHandlerComponent.h"
#include "GameModes/SpaceShooterGameMode.h"
#include "Player/PlayerPawn.h"
#include "Utils/DebugHelper.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"

ABaseEnemy::ABaseEnemy()
{
	PickupHandler = CreateDefaultSubobject<UPickupHandlerComponent>(TEXT("PickupHandler"));

	// Secondary spawn point for dual-shot enemies. Attached to Mesh for socket inheritance.
	SecondaryProjectileSpawnPoint =
		CreateDefaultSubobject<USceneComponent>(TEXT("SecondaryProjectileSpawnPoint"));
	SecondaryProjectileSpawnPoint->SetupAttachment(Mesh);
}

void ABaseEnemy::BeginPlay()
{
	Super::BeginPlay();

	BoxCollision->OnComponentHit.AddDynamic(this, &ThisClass::OnBoxCollisionHit);

	// Randomize speed and direction so enemies have varied movement patterns.
	MovementSpeed     = FMath::FRandRange(500.0f, 1000.0f);
	MovementDirection = FMath::RandBool() ? 1.0f : -1.0f;

	PlaySpawnAnimation();
}

void ABaseEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!CanMove())
	{
		return;
	}

	Fire();
	UpdateLocation(DeltaTime);
}

float ABaseEnemy::TakeDamage(float DamageAmount,
                              const FDamageEvent& DamageEvent,
                              AController* EventInstigator,
                              AActor* DamageCauser)
{
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	return DamageAmount;
}

void ABaseEnemy::OnBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                             AActor* OtherActor,
                                             UPrimitiveComponent* OtherComp,
                                             int32 OtherBodyIndex,
                                             bool bFromSweep,
                                             const FHitResult& SweepResult)
{
	APlayerPawn* PlayerPawn = Cast<APlayerPawn>(OtherActor);
	if (IsValid(PlayerPawn))
	{
		// Ramming: the enemy deals 50 HP damage using the player's controller as instigator.
		// This correctly attributes the damage source for any controller-based damage systems.
		UGameplayStatics::ApplyDamage(this,
		                              50.0f,
		                              PlayerPawn->GetController(),
		                              PlayerPawn,
		                              UDamageType::StaticClass());
	}
}

void ABaseEnemy::OnBoxCollisionHit(UPrimitiveComponent* HitComponent,
                                    AActor* OtherActor,
                                    UPrimitiveComponent* OtherComp,
                                    FVector NormalImpulse,
                                    const FHitResult& Hit)
{
	// Reverse vertical movement direction on boundary wall contact.
	MovementDirection *= -1.0f;
}

// ─── Death ────────────────────────────────────────────────────────────────────

#pragma region Death

void ABaseEnemy::Die()
{
	if (!ensureMsgf(IsValid(GameModeRef),
	                TEXT("ABaseEnemy [%s]: GameModeRef is null in Die()."), *GetName()))
	{
		return;
	}

	GameModeRef->OnEnemyDestruction();

	// Super::Die() handles death sound and death particles.
	Super::Die();

	if (IsValid(PickupHandler))
	{
		PickupHandler->SpawnRandomPickup(GetActorLocation());
	}

	Destroy();
}

#pragma endregion Death

// ─── Movement ─────────────────────────────────────────────────────────────────

#pragma region Movement

void ABaseEnemy::PlaySpawnAnimation()
{
	// Random Y sweep distance so enemies don't all stop at the same depth.
	const float SweepIn = FMath::FRandRange(1200.0f, 1700.0f);
	const FVector ActorStartLocation  = GetActorLocation();
	const FVector ActorTargetLocation = ActorStartLocation + FVector(0.0f, SweepIn, 0.0f);

	ExecuteSpawnAnimation(ActorStartLocation, ActorTargetLocation);
}

void ABaseEnemy::UpdateLocation(const float DeltaTime)
{
	const FVector NewLocation =
		GetActorLocation() + FVector(0.0f, 0.0f, DeltaTime * MovementSpeed * MovementDirection);

	// Sweep=true so WorldStatic walls generate an OnComponentHit event → direction flip.
	SetActorLocation(NewLocation, /*bSweep=*/true);
}

#pragma endregion Movement

// ─── Attack ───────────────────────────────────────────────────────────────────

#pragma region Attack

void ABaseEnemy::Fire()
{
	if (!ensureMsgf(IsValid(ProjectileHandler),
	                TEXT("ABaseEnemy [%s]: ProjectileHandler is null in Fire()."), *GetName()))
	{
		return;
	}

	switch (EnemyType)
	{
	case EEnemyType::EET_SingleShot:
		ProjectileHandler->PrimaryFire(ProjectileSpawnPoint->GetComponentTransform());
		break;

	case EEnemyType::EET_MultipleShots:
		{
			TArray<FTransform> Transforms;
			Transforms.Add(ProjectileSpawnPoint->GetComponentTransform());
			Transforms.Add(SecondaryProjectileSpawnPoint->GetComponentTransform());
			ProjectileHandler->PrimaryFire(Transforms);
		}
		break;

	case EEnemyType::EET_NoShooter:
	default:
		break;
	}
}

#pragma endregion Attack
