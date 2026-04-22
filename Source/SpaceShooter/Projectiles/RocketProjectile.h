#pragma once

#include "CoreMinimal.h"
#include "Projectiles/BaseProjectile.h"
#include "RocketProjectile.generated.h"

/**
 * @class ARocketProjectile
 *
 * A homing projectile that steers toward the nearest ABaseEnemy within its detection volume.
 *
 * Homing mechanism:
 *   - A large UBoxComponent (HomingBox) detects overlapping enemies on BeginPlay.
 *   - The first enemy to enter the HomingBox is locked as HomingEnemy.
 *   - Each tick, UpdateHomingVelocity() lerps ProjectileMovement->Velocity toward
 *     a vector pointing from the rocket to HomingEnemy at HomingSpeed.
 *   - If no enemy enters the HomingBox, the rocket travels in a straight line
 *     (as set by the spawning component).
 *
 * The lerp factor (0.1f) is intentionally small to create a smooth, curved homing arc
 * rather than an instant direction snap. This makes the rocket visually interesting
 * and gives enemies implicit evasion time.
 */
UCLASS()
class SPACESHOOTER_API ARocketProjectile : public ABaseProjectile
{
	GENERATED_BODY()

public:
	ARocketProjectile();

	// ~ AActor interface
	virtual void Tick(float DeltaTime) override;
	// ~ End AActor interface

protected:
	// ~ AActor interface
	virtual void BeginPlay() override;
	// ~ End AActor interface

	// ── Homing ────────────────────────────────────────────────────────────

#pragma region Homing

	/**
	 * Large trigger volume that detects the first enemy entering its bounds.
	 * Intentionally large (1000 x 1500 x 1500 units) so the rocket locks on early
	 * and has room to curve smoothly toward the target.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UBoxComponent> HomingBox;

	/** Overlap callback — locks onto the first ABaseEnemy that enters HomingBox. */
	UFUNCTION()
	void OnHomingBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	                                      AActor* OtherActor,
	                                      UPrimitiveComponent* OtherComp,
	                                      int32 OtherBodyIndex,
	                                      bool bFromSweep,
	                                      const FHitResult& SweepResult);

	/** Returns true if a homing target has been locked. */
	FORCEINLINE bool IsHoming() const { return IsValid(HomingEnemy); }

	/** The locked homing target. Null until an enemy enters HomingBox. Raw pointer is safe here —
	 *  the rocket destroys itself on hit before the enemy is necessarily destroyed. */
	TObjectPtr<class ABaseEnemy> HomingEnemy;

#pragma endregion Homing

	// ── Velocity ──────────────────────────────────────────────────────────

#pragma region Velocity

	/** Maximum travel speed when homing, in cm/s. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	float HomingSpeed{ 4000.0f };

	/**
	 * Called each tick when IsHoming() is true.
	 * Lerps ProjectileMovement->Velocity toward HomingEnemy at HomingSpeed.
	 */
	void UpdateHomingVelocity();

#pragma endregion Velocity
};
