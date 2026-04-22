#include "Player/BaseShip.h"

#include "Components/HealthComponent.h"
#include "Components/ProjectileHandlerComponent.h"
#include "GameModes/SpaceShooterGameMode.h"
#include "Utils/DebugHelper.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

ABaseShip::ABaseShip()
{
	PrimaryActorTick.bCanEverTick = true;

	// BoxCollision is root — all overlap and block responses are handled here.
	// Mesh has collision disabled to avoid duplicate responses.
	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	SetRootComponent(BoxCollision);
	BoxCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BoxCollision->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Overlap);
	// Block WorldStatic so ships are stopped by level boundary walls.
	BoxCollision->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldStatic,
	                                            ECollisionResponse::ECR_Block);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileHandler = CreateDefaultSubobject<UProjectileHandlerComponent>(TEXT("ProjectileHandler"));

	// ProjectileSpawnPoint is attached to Mesh so it inherits mesh socket transforms.
	ProjectileSpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("ProjectileSpawnPoint"));
	ProjectileSpawnPoint->SetupAttachment(Mesh);

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
}

void ABaseShip::BeginPlay()
{
	Super::BeginPlay();

	InitGameModeRef();

	BoxCollision->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnBoxCollisionBeginOverlap);
}

void ABaseShip::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// ─── Box Collision ────────────────────────────────────────────────────────────

#pragma region BoxCollision

void ABaseShip::OnBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                            AActor* OtherActor,
                                            UPrimitiveComponent* OtherComp,
                                            int32 OtherBodyIndex,
                                            bool bFromSweep,
                                            const FHitResult& SweepResult)
{
	// Base implementation is empty. ABaseEnemy overrides this for ramming damage.
}

#pragma endregion BoxCollision

// ─── Movement ─────────────────────────────────────────────────────────────────

#pragma region Movement

void ABaseShip::EnableMovement()
{
	check(!bMovementEnabled);
	bMovementEnabled = true;
}

void ABaseShip::PlaySpawnAnimation()
{
	// No-op in base class. Subclasses provide animation data via their override.
}

void ABaseShip::UpdateAnimatedActorLocation(const FVector& ActorStartLocation,
                                             const FVector& ActorTargetLocation,
                                             const float Delta)
{
	const FVector NewLocation = FMath::Lerp(ActorStartLocation, ActorTargetLocation, Delta);
	SetActorLocation(NewLocation);
}

#pragma endregion Movement

// ─── Utils ────────────────────────────────────────────────────────────────────

#pragma region Utils

float ABaseShip::GetDeltaSeconds() const
{
	UWorld* World = GetWorld();
	check(World);
	return World->GetDeltaSeconds();
}

#pragma endregion Utils

// ─── Damage ───────────────────────────────────────────────────────────────────

#pragma region Damage

float ABaseShip::TakeDamage(float DamageAmount,
                             const FDamageEvent& DamageEvent,
                             AController* EventInstigator,
                             AActor* DamageCauser)
{
	if (!ensureMsgf(IsValid(HealthComponent),
	                TEXT("ABaseShip [%s]: HealthComponent is null in TakeDamage."), *GetName()))
	{
		return 0.0f;
	}

	check(HealthComponent->IsAlive());

	HealthComponent->ReceiveDamage(DamageAmount);

	if (HealthComponent->IsAlive())
	{
		CollisionCameraShake();

		if (IsValid(DamageCauser))
		{
			SpawnHitParticles();
		}
	}
	else
	{
		ExplosionCameraShake();
		Die();
	}

	return DamageAmount;
}

void ABaseShip::SpawnHitParticles()
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("ABaseShip::SpawnHitParticles — World is null.")))
	{
		return;
	}

	if (!ensureMsgf(IsValid(HitParticles),
	                TEXT("ABaseShip [%s]: HitParticles is not set."), *GetName()))
	{
		return;
	}

	UGameplayStatics::SpawnEmitterAtLocation(World, HitParticles, GetActorTransform());
}

#pragma endregion Damage

// ─── Game Mode ────────────────────────────────────────────────────────────────

#pragma region GameMode

void ABaseShip::InitGameModeRef()
{
	UWorld* World = GetWorld();
	check(World);

	GameModeRef = Cast<ASpaceShooterGameMode>(World->GetAuthGameMode());
	if (!ensureMsgf(IsValid(GameModeRef),
	                TEXT("ABaseShip [%s]: Failed to resolve ASpaceShooterGameMode."), *GetName()))
	{
		return;
	}

	GameModeRef->OnEnemySpawn();
}

void ABaseShip::ExplosionCameraShake()
{
	if (!ensureMsgf(IsValid(GameModeRef),
	                TEXT("ABaseShip [%s]: GameModeRef is null in ExplosionCameraShake."), *GetName()))
	{
		return;
	}

	GameModeRef->ExecuteExplosionCameraShake();
}

void ABaseShip::CollisionCameraShake()
{
	if (!ensureMsgf(IsValid(GameModeRef),
	                TEXT("ABaseShip [%s]: GameModeRef is null in CollisionCameraShake."), *GetName()))
	{
		return;
	}

	GameModeRef->ExecuteCollisionCameraShake();
}

#pragma endregion GameMode

// ─── Death ────────────────────────────────────────────────────────────────────

#pragma region Death

void ABaseShip::PlayDeathSound()
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("ABaseShip::PlayDeathSound — World is null.")))
	{
		return;
	}

	if (!ensureMsgf(IsValid(DeathSound),
	                TEXT("ABaseShip [%s]: DeathSound is not set."), *GetName()))
	{
		return;
	}

	UGameplayStatics::PlaySound2D(World, DeathSound);
}

void ABaseShip::SpawnDeathParticles()
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("ABaseShip::SpawnDeathParticles — World is null.")))
	{
		return;
	}

	if (!ensureMsgf(IsValid(DeathParticles),
	                TEXT("ABaseShip [%s]: DeathParticles is not set."), *GetName()))
	{
		return;
	}

	UGameplayStatics::SpawnEmitterAtLocation(World, DeathParticles, GetActorTransform());
}

void ABaseShip::Die()
{
	PlayDeathSound();
	SpawnDeathParticles();
	// Subclasses extend this: ABaseEnemy notifies the game mode, spawns pickups, and destroys self.
	// APlayerPawn simply calls Destroy().
}

#pragma endregion Death
