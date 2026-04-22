#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BaseProjectile.generated.h"

/**
 * @class ABaseProjectile
 *
 * Base class for all projectiles in the SpaceShooter game.
 *
 * Architecture:
 *   - Root component is a UBoxComponent (BoxCollision) used for overlap-based hit detection.
 *   - A UStaticMeshComponent (Mesh) provides the visual with collision disabled (no double-hits).
 *   - A UProjectileMovementComponent handles velocity and gravity-free travel.
 *
 * Collision routing:
 *   OnBoxCollisionBeginOverlap() dispatches based on ownership:
 *   - Environment tag → destroy self.
 *   - Enemy projectile hitting APlayerPawn → apply damage to player + camera shake + destroy.
 *   - Player projectile hitting ABaseEnemy → apply damage to enemy + destroy.
 *
 * Subclasses (e.g. ARocketProjectile) extend this with homing behaviour by overriding Tick()
 * and modifying ProjectileMovement->Velocity each frame.
 */
UCLASS()
class SPACESHOOTER_API ABaseProjectile : public AActor
{
	GENERATED_BODY()

public:
	ABaseProjectile();

	// ~ AActor interface
	virtual void Tick(float DeltaTime) override;
	// ~ End AActor interface

protected:
	// ~ AActor interface
	virtual void BeginPlay() override;
	// ~ End AActor interface

	/**
	 * Returns true if this projectile's owner is a APlayerPawn.
	 * Used in OnBoxCollisionBeginOverlap() to determine which side fired the projectile.
	 */
	bool IsOwnedByPlayer() const;

	/** Damage this projectile applies on a successful hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	float Damage{ 10.0f };

	// ── Box Collision ─────────────────────────────────────────────────────

#pragma region BoxCollision

	/** Root collision component. QueryOnly — we use overlaps, not physics simulation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UBoxComponent> BoxCollision;

	/**
	 * Overlap callback. Routes damage to the correct target based on the projectile's owner
	 * and the overlapping actor's type.
	 */
	UFUNCTION()
	void OnBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	                                AActor* OtherActor,
	                                UPrimitiveComponent* OtherComp,
	                                int32 OtherBodyIndex,
	                                bool bFromSweep,
	                                const FHitResult& SweepResult);

#pragma endregion BoxCollision

	/** Visual mesh. Collision disabled — BoxCollision handles all hit detection. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UStaticMeshComponent> Mesh;

	/** Drives the projectile's velocity each frame. GravityScale is 0 for space travel. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UProjectileMovementComponent> ProjectileMovement;

	// ── Sound ─────────────────────────────────────────────────────────────

#pragma region Sound

	/** Plays FireSound at the projectile's location on BeginPlay. Must be set in Blueprint. */
	void PlayFireSound();

	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TObjectPtr<class USoundBase> FireSound;

#pragma endregion Sound

	// ── Game Mode ─────────────────────────────────────────────────────────

#pragma region GameMode

	/**
	 * Resolves and caches a reference to ASpaceShooterGameMode.
	 * Also calls GameModeRef->OnEnemySpawn() to register this projectile's spawn
	 * (incrementing the alive enemy count — see ABaseProjectile design note below).
	 *
	 * Design note: Calling OnEnemySpawn() from a projectile's BeginPlay seems counterintuitive.
	 * This is carried over from the original course code and reflects the game mode's
	 * use of AliveEnemyCount as a general "active entity" counter, not strictly an enemy counter.
	 */
	void InitGameModeRef();

	/** Cached reference to the game mode. Resolved once in BeginPlay(). */
	TObjectPtr<class ASpaceShooterGameMode> GameModeRef;

#pragma endregion GameMode
};
