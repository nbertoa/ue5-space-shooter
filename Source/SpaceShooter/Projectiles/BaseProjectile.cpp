#include "Projectiles/BaseProjectile.h"

#include "Enemies/BaseEnemy.h"
#include "GameModes/SpaceShooterGameMode.h"
#include "Player/PlayerPawn.h"
#include "Utils/DebugHelper.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ABaseProjectile::ABaseProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	// BoxCollision is the root and the sole collision source.
	// The mesh has collision disabled to avoid double-hits.
	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	SetRootComponent(BoxCollision);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Gravity scale 0: space environment, no gravity.
	// Initial velocity is set by the spawning component via ProjectileMovement->Velocity.
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->Velocity.X = 0.0f;
	ProjectileMovement->Velocity.Z = 0.0f;
}

void ABaseProjectile::BeginPlay()
{
	Super::BeginPlay();

	InitGameModeRef();

	BoxCollision->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnBoxCollisionBeginOverlap);

	PlayFireSound();
}

void ABaseProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	// Base projectiles travel in a straight line — UProjectileMovementComponent handles it.
	// ARocketProjectile overrides Tick() to apply homing velocity corrections.
}

bool ABaseProjectile::IsOwnedByPlayer() const
{
	return IsValid(GetOwner()) && Cast<APlayerPawn>(GetOwner()) != nullptr;
}

// ─── Box Collision ────────────────────────────────────────────────────────────

#pragma region BoxCollision

void ABaseProjectile::OnBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                                  AActor* OtherActor,
                                                  UPrimitiveComponent* OtherComp,
                                                  int32 OtherBodyIndex,
                                                  bool bFromSweep,
                                                  const FHitResult& SweepResult)
{
	if (!IsValid(OtherActor))
	{
		return;
	}

	if (OtherActor->ActorHasTag(TEXT("Environment")))
	{
		// Hit a boundary wall — destroy self, no damage.
		Destroy();
		return;
	}

	if (!IsOwnedByPlayer())
	{
		// Enemy projectile: only damages the player.
		APlayerPawn* Player = Cast<APlayerPawn>(OtherActor);
		if (IsValid(Player))
		{
			UGameplayStatics::ApplyDamage(Player, Damage,
			                             /*EventInstigator=*/nullptr,
			                             /*DamageCauser=*/this,
			                             UDamageType::StaticClass());

			if (!ensureMsgf(IsValid(GameModeRef),
			                TEXT("ABaseProjectile::OnBoxCollisionBeginOverlap — GameModeRef is null.")))
			{
				return;
			}
			GameModeRef->ExecuteCollisionCameraShake();
			Destroy();
		}
	}
	else
	{
		// Player projectile: only damages enemies.
		ABaseEnemy* Enemy = Cast<ABaseEnemy>(OtherActor);
		if (IsValid(Enemy))
		{
			UGameplayStatics::ApplyDamage(Enemy, Damage,
			                             /*EventInstigator=*/nullptr,
			                             /*DamageCauser=*/this,
			                             UDamageType::StaticClass());
			Destroy();
		}
	}
}

#pragma endregion BoxCollision

// ─── Sound ────────────────────────────────────────────────────────────────────

#pragma region Sound

void ABaseProjectile::PlayFireSound()
{
	if (!ensureMsgf(IsValid(FireSound),
	                TEXT("ABaseProjectile [%s]: FireSound is not set — no audio will play."),
	                *GetName()))
	{
		return;
	}

	UGameplayStatics::PlaySound2D(GetWorld(), FireSound);
}

#pragma endregion Sound

// ─── Game Mode ────────────────────────────────────────────────────────────────

#pragma region GameMode

void ABaseProjectile::InitGameModeRef()
{
	UWorld* World = GetWorld();
	check(World);

	GameModeRef = Cast<ASpaceShooterGameMode>(World->GetAuthGameMode());
	if (!ensureMsgf(IsValid(GameModeRef),
	                TEXT("ABaseProjectile [%s]: Failed to resolve ASpaceShooterGameMode."),
	                *GetName()))
	{
		return;
	}

	GameModeRef->OnEnemySpawn();
}

#pragma endregion GameMode
