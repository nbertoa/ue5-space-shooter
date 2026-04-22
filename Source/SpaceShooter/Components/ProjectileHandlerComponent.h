#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProjectileHandlerComponent.generated.h"

/**
 * @class UProjectileHandlerComponent
 *
 * Manages all projectile firing logic for ABaseShip-derived actors (player and enemies).
 *
 * Three fire modes are supported:
 *
 *   - PrimaryFire:    Spawns one projectile per call (or one per spawn point in the array overload),
 *                     with small random Z-offset and roll variation for visual spread.
 *
 *   - PoweredUpFire:  Spawns PoweredUpProjectilesCount projectiles in a fan pattern,
 *                     each offset along Z by a fixed step. Triggered by the PoweredUp pickup.
 *
 *   - RocketFire:     Spawns two homing rockets in a tight spread. Triggered by the Rocket pickup.
 *
 * All three modes share a single CanFire flag gated by a FTimerHandle. After firing,
 * CanFire is set to false and re-enabled after the corresponding fire rate delay.
 * This prevents frame-rate-dependent fire rates and acts as a simple cooldown.
 *
 * The component always sets the spawned projectile's owner to GetOwner() so that
 * ABaseProjectile::IsOwnedByPlayer() can distinguish player vs. enemy projectiles
 * for collision damage routing.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class SPACESHOOTER_API UProjectileHandlerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UProjectileHandlerComponent();

	/**
	 * Fires one primary projectile per transform in the array.
	 * Used by multi-spawn-point enemies (EET_MultipleShots).
	 *
	 * @param SpawnPointTransforms  Array of world transforms for each spawn point.
	 */
	void PrimaryFire(const TArray<FTransform>& SpawnPointTransforms);

	/**
	 * Fires a single primary projectile from the given spawn point.
	 * Used by single-spawn-point ships (player and EET_SingleShot enemies).
	 *
	 * @param SpawnPointTransform  World transform of the projectile spawn point.
	 */
	void PrimaryFire(const FTransform& SpawnPointTransform);

	/**
	 * Fires a fan of PoweredUpProjectilesCount projectiles.
	 * Requires the player to have collected a PoweredUp pickup first.
	 *
	 * @param SpawnPointTransform  World transform of the projectile spawn point.
	 */
	void PoweredUpFire(const FTransform& SpawnPointTransform);

	/**
	 * Fires two homing rocket projectiles in a tight vertical spread.
	 * Requires the player to have collected a Rocket pickup first.
	 *
	 * @param SpawnPointTransform  World transform of the projectile spawn point.
	 */
	void RocketFire(const FTransform& SpawnPointTransform);

protected:
	// ~ UActorComponent interface
	virtual void BeginPlay() override;
	// ~ End UActorComponent interface

private:
	/**
	 * Timer callback that re-enables firing after the cooldown expires.
	 * Bound to CanFireTimer via SetTimer().
	 */
	UFUNCTION()
	void EnableFire();

	/** Cooldown timer handle shared across all fire modes. */
	FTimerHandle CanFireTimer;

	/** True when the component is allowed to fire. Reset to false on each fire; restored by EnableFire(). */
	bool bCanFire{ true };

	// ── Primary Fire ──────────────────────────────────────────────────────

#pragma region PrimaryFire

	/** Internal spawn for a single primary projectile. */
	void SpawnPrimaryFire(const FTransform& SpawnPointTransform);

	/**
	 * Computes a slightly randomized spawn location for the primary projectile.
	 * Adds a random Z offset within ±140 units to create visual spread.
	 */
	FVector GetPrimaryFireLocation(const FTransform& SpawnPointTransform) const;

	/**
	 * Computes a slightly randomized spawn rotation for the primary projectile.
	 * Adds a random roll within ±5 degrees.
	 */
	FRotator GetPrimaryFireRotation(const FTransform& SpawnPointTransform) const;

	/** Minimum time between primary fire shots, in seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "Settings | Primary Fire")
	float PrimaryFireRate{ 0.1f };

	/** The class to spawn for primary fire. Must be set in the Blueprint defaults. */
	UPROPERTY(EditDefaultsOnly, Category = "Settings | Primary Fire")
	TSubclassOf<class ABaseProjectile> PrimaryProjectileClass;

#pragma endregion PrimaryFire

	// ── Powered Up Fire ───────────────────────────────────────────────────

#pragma region PoweredUpFire

	/** Internal spawn for the powered-up fan of projectiles. */
	void SpawnPoweredUpFire(const FTransform& SpawnPointTransform);

	/** Minimum time between powered-up fire shots, in seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "Settings | Powered Up Fire")
	float PoweredUpFireRate{ 0.1f };

	/** Number of projectiles in the powered-up fan spread. */
	UPROPERTY(EditDefaultsOnly, Category = "Settings | Powered Up Fire")
	int32 PoweredUpProjectilesCount{ 4 };

	/** The class to spawn for powered-up fire. Must be set in the Blueprint defaults. */
	UPROPERTY(EditDefaultsOnly, Category = "Settings | Powered Up Fire")
	TSubclassOf<class ABaseProjectile> PoweredUpProjectileClass;

#pragma endregion PoweredUpFire

	// ── Rocket Fire ───────────────────────────────────────────────────────

#pragma region RocketFire

	/** Internal spawn for the two-rocket salvo. */
	void SpawnRocketFire(const FTransform& SpawnPointTransform);

	/** Cooldown after a rocket salvo, in seconds. Longer than primary to balance the homing advantage. */
	UPROPERTY(EditDefaultsOnly, Category = "Settings | Rocket Fire")
	float RocketFireRate{ 1.0f };

	/** The class to spawn for rocket fire. Must be an ARocketProjectile subclass. */
	UPROPERTY(EditDefaultsOnly, Category = "Settings | Rocket Fire")
	TSubclassOf<class ABaseProjectile> RocketProjectileClass;

#pragma endregion RocketFire
};
