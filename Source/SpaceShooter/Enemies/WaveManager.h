#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WaveManager.generated.h"

/**
 * @class AWaveManager
 *
 * Manages the sequential spawning of enemy waves and the final boss.
 *
 * Wave lifecycle:
 *   1. BeginPlay() sets a 3-second timer before the first wave spawns.
 *   2. SpawnNewWave() randomizes CurrentWaveEnemyCount in [MinEnemiesPerWave, MaxEnemiesPerWave],
 *      spawns that many enemies at random points between StartSpawnPoint and EndSpawnPoint,
 *      and sets bWaveSpawned = true.
 *   3. Each tick checks AreCurrentWaveEnemiesKilled(). When the count reaches zero:
 *      - If more waves remain: wait 2 seconds, increment CurrentWaveIndex, spawn next wave.
 *      - If all waves are done and boss not spawned: wait 3 seconds and spawn the boss.
 *   4. OnEnemyDestruction() is called by ASpaceShooterGameMode each time an enemy dies,
 *      decrementing CurrentWaveEnemyCount or setting bIsBossKilled.
 *
 * Design note: Enemy count tracking is done here rather than in the game mode because
 * AWaveManager owns the wave state machine and is the natural owner of per-wave counters.
 * ASpaceShooterGameMode is a thin coordinator that delegates to AWaveManager.
 */
UCLASS()
class SPACESHOOTER_API AWaveManager : public AActor
{
	GENERATED_BODY()

public:
	AWaveManager();

	virtual void Tick(float DeltaTime) override;

	/** Called by ASpaceShooterGameMode when any enemy is destroyed. Decrements wave counter. */
	void OnEnemyDestruction();

	/** Returns true after the boss has been killed. Used by the game mode for win condition. */
	FORCEINLINE bool IsBossKilled() const { return bIsBossKilled; }

protected:
	virtual void BeginPlay() override;

private:

#pragma region Wave

	/** Randomizes enemy count and triggers SpawnWaveEnemies(). */
	void SpawnNewWave();

	/** Returns true when all enemies in the current wave have been destroyed. */
	bool AreCurrentWaveEnemiesKilled() const;

	/** Returns true if there are more waves left to spawn (CurrentWaveIndex < WaveCount). */
	bool AreRemainingWaves() const;

	/** Index of the currently active wave. Starts at 0, incremented after each wave is cleared. */
	int32 CurrentWaveIndex{ 0 };

	/** True once SpawnWaveEnemies() has been called for the current wave. */
	bool bWaveSpawned{ false };

	/** Total number of waves before the boss spawns. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	int32 WaveCount{ 3 };

	/** Number of living enemies remaining in the current wave. Decremented by OnEnemyDestruction(). */
	int32 CurrentWaveEnemyCount{ 0 };

	/** Shared timer handle for both inter-wave delays and boss spawn delay. */
	FTimerHandle SpawnEnemiesTimer;

#pragma endregion Wave

#pragma region Spawn

	/** Spawns CurrentWaveEnemyCount enemies at random locations between the spawn points. */
	void SpawnWaveEnemies();

	/** Returns a random world location lerped between StartSpawnPoint and EndSpawnPoint. */
	FVector GetRandomSpawnLocation() const;

	/** One end of the enemy spawn range. Set in the Level Editor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class ATargetPoint> StartSpawnPoint;

	/** Other end of the enemy spawn range. Set in the Level Editor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class ATargetPoint> EndSpawnPoint;

	/** Returns a random count in [MinEnemiesPerWave, MaxEnemiesPerWave]. */
	int32 GetEnemiesToSpawn() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	int32 MinEnemiesPerWave{ 1 };

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	int32 MaxEnemiesPerWave{ 3 };

	/** Returns a random class from EnemyClasses. */
	const TSubclassOf<class ABaseEnemy>& GetRandomEnemyClass() const;

	/** Pool of enemy classes to choose from when spawning a wave. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	TArray<TSubclassOf<class ABaseEnemy>> EnemyClasses;

	/** Spawns BossClass at the midpoint between the spawn points. */
	void SpawnBoss();

	/** Returns the world location at the midpoint of the spawn range. */
	FVector GetBossLocation() const;

	/** True once the boss has been destroyed. Win condition. */
	bool bIsBossKilled{ false };

	/** True once SpawnBoss() has been called. Prevents re-spawning. */
	bool bIsBossSpawned{ false };

	/** The enemy class to use for the boss. Must be set in the Level Editor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	TSubclassOf<class ABaseEnemy> BossClass;

#pragma endregion Spawn
};
