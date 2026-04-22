#include "Enemies/WaveManager.h"

#include "Enemies/BaseEnemy.h"
#include "Utils/DebugHelper.h"
#include "Engine/TargetPoint.h"
#include "TimerManager.h"

AWaveManager::AWaveManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AWaveManager::BeginPlay()
{
	Super::BeginPlay();

	// First wave spawns after a 3-second delay to give the player time to orient.
	GetWorld()->GetTimerManager().SetTimer(SpawnEnemiesTimer,
	                                       this,
	                                       &ThisClass::SpawnNewWave,
	                                       3.0f,
	                                       /*bLoop=*/false);
}

void AWaveManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Once the boss has spawned, the wave machine is done — stop checking.
	if (bIsBossSpawned)
	{
		return;
	}

	if (bWaveSpawned && AreCurrentWaveEnemiesKilled())
	{
		++CurrentWaveIndex;

		if (AreRemainingWaves())
		{
			// More waves remain — pause 2 seconds then spawn the next wave.
			bWaveSpawned = false;
			GetWorld()->GetTimerManager().SetTimer(SpawnEnemiesTimer,
			                                       this,
			                                       &ThisClass::SpawnNewWave,
			                                       2.0f,
			                                       /*bLoop=*/false);
		}
		else
		{
			// All waves cleared — spawn the boss after a dramatic 3-second pause.
			bIsBossSpawned = true;
			GetWorld()->GetTimerManager().SetTimer(SpawnEnemiesTimer,
			                                       this,
			                                       &ThisClass::SpawnBoss,
			                                       3.0f,
			                                       /*bLoop=*/false);
		}
	}
}

void AWaveManager::OnEnemyDestruction()
{
	if (!AreRemainingWaves())
	{
		// All waves cleared and boss was active — boss has been killed.
		bIsBossKilled = true;
	}
	else
	{
		// A regular wave enemy was killed — should never go below 0.
		check(!AreCurrentWaveEnemiesKilled());
		--CurrentWaveEnemyCount;

		UE_LOG(LogSpaceShooter, Log,
		       TEXT("AWaveManager: Enemy destroyed — %d remain in wave %d."),
		       CurrentWaveEnemyCount, CurrentWaveIndex);
	}
}

// ─── Wave ─────────────────────────────────────────────────────────────────────

#pragma region Wave

void AWaveManager::SpawnNewWave()
{
	CurrentWaveEnemyCount = GetEnemiesToSpawn();

	UE_LOG(LogSpaceShooter, Log,
	       TEXT("AWaveManager: Starting wave %d with %d enemies."),
	       CurrentWaveIndex, CurrentWaveEnemyCount);

	SpawnWaveEnemies();
}

bool AWaveManager::AreCurrentWaveEnemiesKilled() const
{
	return CurrentWaveEnemyCount == 0;
}

bool AWaveManager::AreRemainingWaves() const
{
	return CurrentWaveIndex < WaveCount;
}

#pragma endregion Wave

// ─── Spawn ────────────────────────────────────────────────────────────────────

#pragma region Spawn

void AWaveManager::SpawnWaveEnemies()
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("AWaveManager::SpawnWaveEnemies — World is null.")))
	{
		return;
	}

	if (!ensureMsgf(!EnemyClasses.IsEmpty(),
	                TEXT("AWaveManager: EnemyClasses is empty — no enemies will spawn.")))
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 i = 0; i < CurrentWaveEnemyCount; ++i)
	{
		World->SpawnActor<ABaseEnemy>(GetRandomEnemyClass(),
		                              GetRandomSpawnLocation(),
		                              FRotator::ZeroRotator,
		                              Params);
	}

	bWaveSpawned = true;
}

FVector AWaveManager::GetRandomSpawnLocation() const
{
	if (!ensureMsgf(IsValid(StartSpawnPoint) && IsValid(EndSpawnPoint),
	                TEXT("AWaveManager: StartSpawnPoint or EndSpawnPoint is not set.")))
	{
		return FVector::ZeroVector;
	}

	const float Alpha = FMath::RandRange(0.0f, 1.0f);
	return FMath::Lerp(StartSpawnPoint->GetActorLocation(),
	                   EndSpawnPoint->GetActorLocation(),
	                   Alpha);
}

int32 AWaveManager::GetEnemiesToSpawn() const
{
	check(MinEnemiesPerWave <= MaxEnemiesPerWave);
	return FMath::RandRange(MinEnemiesPerWave, MaxEnemiesPerWave);
}

const TSubclassOf<class ABaseEnemy>& AWaveManager::GetRandomEnemyClass() const
{
	check(!EnemyClasses.IsEmpty());
	const int32 Index = FMath::RandRange(0, EnemyClasses.Num() - 1);
	return EnemyClasses[Index];
}

void AWaveManager::SpawnBoss()
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("AWaveManager::SpawnBoss — World is null.")))
	{
		return;
	}

	if (!ensureMsgf(BossClass,
	                TEXT("AWaveManager: BossClass is not set — boss will not spawn.")))
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	World->SpawnActor<ABaseEnemy>(BossClass,
	                              GetBossLocation(),
	                              FRotator::ZeroRotator,
	                              Params);

	UE_LOG(LogSpaceShooter, Log, TEXT("AWaveManager: Boss spawned."));
}

FVector AWaveManager::GetBossLocation() const
{
	if (!ensureMsgf(IsValid(StartSpawnPoint) && IsValid(EndSpawnPoint),
	                TEXT("AWaveManager: SpawnPoints not set for boss location.")))
	{
		return FVector::ZeroVector;
	}

	// Boss spawns at the midpoint of the spawn range.
	return FMath::Lerp(StartSpawnPoint->GetActorLocation(),
	                   EndSpawnPoint->GetActorLocation(),
	                   0.5f);
}

#pragma endregion Spawn
