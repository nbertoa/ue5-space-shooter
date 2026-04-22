#pragma once

#include "CoreMinimal.h"
#include "SpaceShooterGameModeBase.h"
#include "SpaceShooterGameMode.generated.h"

/**
 * @class ASpaceShooterGameMode
 *
 * The game mode for the SpaceShooter level. Acts as a thin coordinator between
 * enemy lifecycle events and the AWaveManager.
 *
 * Responsibilities:
 *   - Maintains AliveEnemyCount as a global counter of active enemies (ships and projectiles).
 *   - Routes OnEnemySpawn() / OnEnemyDestruction() calls from ABaseShip and ABaseProjectile
 *     subclasses to AWaveManager::OnEnemyDestruction() on destruction.
 *   - Exposes BlueprintImplementableEvents for camera shakes, allowing the BP subclass
 *     to configure the shake assets without touching C++.
 *
 * Design note: ABaseShip::InitGameModeRef() calls OnEnemySpawn() on BeginPlay of every ship
 * AND projectile. This means AliveEnemyCount counts both enemies and projectiles, making it
 * unsuitable as a pure enemy counter. AWaveManager::CurrentWaveEnemyCount is the authoritative
 * per-wave counter; AliveEnemyCount is retained from the original course architecture.
 */
UCLASS()
class SPACESHOOTER_API ASpaceShooterGameMode : public ASpaceShooterGameModeBase
{
	GENERATED_BODY()

public:
	/** Called by ABaseShip::InitGameModeRef() on every ship/projectile BeginPlay(). */
	void OnEnemySpawn();

	/** Called by ABaseEnemy::Die(). Decrements AliveEnemyCount and notifies AWaveManager. */
	void OnEnemyDestruction();

	/** Blueprint-implemented explosion camera shake (heavy). Triggered on lethal hits. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Camera Shake")
	void ExecuteExplosionCameraShake();

	/** Blueprint-implemented collision camera shake (light). Triggered on non-lethal hits. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Camera Shake")
	void ExecuteCollisionCameraShake();

protected:
	virtual void BeginPlay() override;

private:
	/** The WaveManager class to search for in the level on BeginPlay(). */
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TSubclassOf<class AWaveManager> WaveManagerClass;

	/** Cached reference to the WaveManager actor found in the level. */
	TObjectPtr<class AWaveManager> WaveManager;

	/**
	 * Total count of active enemies + projectiles. Incremented on spawn, decremented on destruction.
	 * Must never go below 0 — enforced by check() in OnEnemyDestruction().
	 */
	int32 AliveEnemyCount{ 0 };
};
