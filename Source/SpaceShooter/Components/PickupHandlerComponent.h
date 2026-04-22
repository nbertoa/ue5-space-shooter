#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PickupHandlerComponent.generated.h"

/**
 * @class UPickupHandlerComponent
 *
 * Manages pickup item drop logic for enemy ships.
 *
 * When an enemy is destroyed, it calls SpawnRandomPickup() which:
 *   1. Checks a probability roll against DropRate.
 *   2. If the roll passes, selects a random class from PickupClasses and spawns it at the given location.
 *
 * Design note: The component holds no reference to APickup instances after spawning —
 * spawned pickups are fully autonomous actors that manage their own homing and collection logic.
 * This component is purely a spawn-time decision maker.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class SPACESHOOTER_API UPickupHandlerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPickupHandlerComponent();

	/**
	 * Attempts to spawn a random pickup at the given world location.
	 * Respects DropRate probability — no pickup is spawned if the roll fails.
	 *
	 * @param Location  The world-space location at which to spawn the pickup (typically the enemy's death location).
	 */
	void SpawnRandomPickup(const FVector& Location);

protected:
	/** Pool of pickup classes to choose from when a drop is triggered. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings")
	TArray<TSubclassOf<class APickup>> PickupClasses;

	/**
	 * Probability that a pickup drops on enemy death, in [0, 1].
	 * 0 = never drop, 1 = always drop.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings")
	float DropRate{ 0.5f };

private:
	/**
	 * Returns a reference to a randomly selected class from PickupClasses.
	 * Callers must ensure PickupClasses is non-empty before calling (guarded by check()).
	 *
	 * @return  A random TSubclassOf<APickup> from the configured pool.
	 */
	const TSubclassOf<class APickup>& GetRandomPickupClass() const;
};
