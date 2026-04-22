#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

/**
 * @class UHealthComponent
 *
 * General-purpose health management component usable by any AActor subclass.
 *
 * Responsibilities:
 *   - Tracks CurrentHealth within [0, MaxHealth].
 *   - Applies damage and instant recovery via ReceiveDamage() and Recover().
 *   - Optionally regenerates health over time each tick at RecoveryRate units/second.
 *   - Exposes IsAlive() and GetHealthPercent() for external queries (e.g. HUD, death logic).
 *
 * Design note: This component intentionally does NOT call Die() or broadcast a death delegate.
 * The owning actor is responsible for querying IsAlive() after TakeDamage() and reacting
 * accordingly. This keeps the component stateless with respect to actor lifecycle and avoids
 * coupling it to any specific death flow.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class SPACESHOOTER_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	// ~ UActorComponent interface
	virtual void TickComponent(float DeltaTime,
	                           ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	// ~ End UActorComponent interface

	/**
	 * Reduces CurrentHealth by Amount, clamped to [0, MaxHealth].
	 * Caller must verify IsAlive() before calling — check() fires if the actor is already dead.
	 *
	 * @param Amount  Damage to apply. Should be > 0.
	 */
	void ReceiveDamage(float Amount);

	/**
	 * Returns true if CurrentHealth is greater than zero (using FMath::IsNearlyZero for float safety).
	 */
	bool IsAlive() const;

	/**
	 * Returns CurrentHealth / MaxHealth in [0, 1]. Used by the HUD health bar.
	 */
	float GetHealthPercent() const;

	/**
	 * Instantly restores Amount health, clamped to [0, MaxHealth].
	 * Used by pickup items.
	 *
	 * @param Amount  Health to restore. Should be > 0.
	 */
	void Recover(float Amount);

protected:
	// ~ UActorComponent interface
	virtual void BeginPlay() override;
	// ~ End UActorComponent interface

private:
	/** Current health value. Initialized to MaxHealth in BeginPlay(). */
	float CurrentHealth{ 0.0f };

	/** Maximum health. Also the initial health value on BeginPlay(). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	float MaxHealth{ 100.0f };

	/**
	 * Passive health regeneration rate in units per second.
	 * Set to 0 to disable passive regen entirely.
	 * Validated >= 0 in BeginPlay() via check().
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	float RecoveryRate{ 0.0f };

	/** Returns true if RecoveryRate > 0 (passive regen is active). */
	bool CanRecoverHealth() const;

	/**
	 * Called every tick when CanRecoverHealth() is true.
	 * Adds RecoveryRate * DeltaTime to CurrentHealth, clamped to MaxHealth.
	 *
	 * @param DeltaTime  Time elapsed since last tick, in seconds.
	 */
	void RecoverHealth(float DeltaTime);
};
