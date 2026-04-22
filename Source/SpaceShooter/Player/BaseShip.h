#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "BaseShip.generated.h"

/**
 * @class ABaseShip
 *
 * Abstract base class for all ships in the SpaceShooter game (player and enemies).
 *
 * Provides shared infrastructure:
 *   - BoxCollision root component for overlap/block collision.
 *   - UStaticMeshComponent for visuals (collision disabled — BoxCollision handles it).
 *   - UHealthComponent for health tracking, damage reception, and death detection.
 *   - UProjectileHandlerComponent for all fire modes.
 *   - USceneComponent ProjectileSpawnPoint for the primary projectile origin.
 *   - TakeDamage() override that delegates to HealthComponent and calls Die() when health reaches zero.
 *   - Spawn animation contract: PlaySpawnAnimation() (overridden by subclasses) triggers a
 *     Blueprint-implemented animation via BlueprintImplementableEvent.
 *   - bMovementEnabled gate: ships start immobile and EnableMovement() opens movement.
 *     This allows the spawn animation to complete before gameplay begins.
 */
UCLASS()
class SPACESHOOTER_API ABaseShip : public APawn
{
	GENERATED_BODY()

public:
	ABaseShip();

	// ~ APawn interface
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount,
	                         const FDamageEvent& DamageEvent,
	                         AController* EventInstigator,
	                         AActor* DamageCauser) override;
	// ~ End APawn interface

protected:
	// ~ AActor interface
	virtual void BeginPlay() override;
	// ~ End AActor interface

	// ── Box Collision ─────────────────────────────────────────────────────

#pragma region BoxCollision

	/** Root collision component. Responds to WorldStatic (level boundaries) as Block; everything else Overlap. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UBoxComponent> BoxCollision;

	/** Called when BoxCollision overlaps another actor. Overridden in ABaseEnemy for ramming logic. */
	UFUNCTION()
	virtual void OnBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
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

	// ── Movement ──────────────────────────────────────────────────────────

#pragma region Movement

	/**
	 * Triggers the spawn animation. Called in BeginPlay() of each subclass.
	 * The base implementation does nothing — subclasses must override to provide animation data.
	 */
	virtual void PlaySpawnAnimation();

	/**
	 * Blueprint-callable interpolation helper for spawn animations.
	 * Moves the actor from ActorStartLocation to ActorTargetLocation based on Delta (0→1).
	 */
	UFUNCTION(BlueprintCallable, Category = "Movement")
	virtual void UpdateAnimatedActorLocation(const FVector& ActorStartLocation,
	                                         const FVector& ActorTargetLocation,
	                                         float Delta);

	/**
	 * Opens the movement gate. Called by Blueprint at the end of the spawn animation.
	 * Subclasses (APlayerPawn) override this to also initialize movement-related state.
	 */
	UFUNCTION(BlueprintCallable, Category = "Movement")
	virtual void EnableMovement();

	/** Returns true if the ship is allowed to move (spawn animation has completed). */
	FORCEINLINE bool CanMove() const { return bMovementEnabled; }

	/** False until EnableMovement() is called at the end of the spawn animation. */
	bool bMovementEnabled{ false };

#pragma endregion Movement

	// ── Attack ────────────────────────────────────────────────────────────

#pragma region Attack

	/** World-space origin for the primary projectile spawn. Attached to Mesh. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class USceneComponent> ProjectileSpawnPoint;

	/** Manages all fire modes. Shared by player and enemies. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UProjectileHandlerComponent> ProjectileHandler;

#pragma endregion Attack

	// ── Utils ─────────────────────────────────────────────────────────────

#pragma region Utils

	/** Convenience wrapper: returns World->GetDeltaSeconds(). Asserts World is valid. */
	float GetDeltaSeconds() const;

#pragma endregion Utils

	// ── Health & Damage ───────────────────────────────────────────────────

#pragma region Health

	/** Tracks current health, handles damage and passive regeneration. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UHealthComponent> HealthComponent;

#pragma endregion Health

#pragma region Damage

	/** Particle effect spawned at the ship's location on non-lethal hits. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings")
	TObjectPtr<class UParticleSystem> HitParticles;

	/** Spawns HitParticles at the actor's current world transform. */
	void SpawnHitParticles();

#pragma endregion Damage

	// ── Game Mode ─────────────────────────────────────────────────────────

#pragma region GameMode

	/** Resolves and caches ASpaceShooterGameMode. Called once in BeginPlay(). */
	void InitGameModeRef();

	/** Calls GameModeRef->ExecuteExplosionCameraShake(). Used on lethal hits. */
	void ExplosionCameraShake();

	/** Calls GameModeRef->ExecuteCollisionCameraShake(). Used on non-lethal hits. */
	void CollisionCameraShake();

	/** Cached reference to the game mode. Resolved once in BeginPlay(). */
	TObjectPtr<class ASpaceShooterGameMode> GameModeRef;

#pragma endregion GameMode

	// ── Death ─────────────────────────────────────────────────────────────

#pragma region Death

	/** Sound played when this ship is destroyed. Must be set in Blueprint. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings")
	TObjectPtr<class USoundBase> DeathSound;

	void PlayDeathSound();

	/** Particle effect spawned at the ship's location on death. Must be set in Blueprint. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings")
	TObjectPtr<class UParticleSystem> DeathParticles;

	void SpawnDeathParticles();

	/**
	 * Called by TakeDamage() when health reaches zero.
	 * Plays death sound and spawns death particles. Subclasses extend this
	 * to also notify the game mode, spawn pickups, and destroy the actor.
	 */
	virtual void Die();

#pragma endregion Death
};
