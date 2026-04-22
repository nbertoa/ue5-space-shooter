#pragma once

#include "CoreMinimal.h"
#include "Player/BaseShip.h"
#include "InputActionValue.h"
#include "PlayerPawn.generated.h"

/**
 * @class APlayerPawn
 *
 * The player-controlled ship. Extends ABaseShip with:
 *
 *   - Enhanced Input bindings (Move, PrimaryFire, RocketFire).
 *   - Smooth location interpolation via FMath::VInterpTo — vertical and horizontal axes
 *     are updated independently each frame to allow diagonal movement.
 *   - Mesh pitch rotation that tilts the ship visually during vertical movement.
 *   - Spawn animation triggered in BeginPlay() via the BlueprintImplementableEvent
 *     ExecuteMeshAnimation() — implemented in the BP subclass.
 *   - HUD integration: resolves UPlayerOverlay from APlayerHUD and updates the health bar each tick.
 *   - Power-up flags: bEnablePoweredUpFire and bEnableRocketFire are set by APickup
 *     and consumed by the corresponding fire handlers.
 *
 * Movement architecture:
 *   HandleMoveAction() updates TargetActorVerticalLocation and TargetActorHorizontalLocation
 *   each frame the input is held. UpdateActorLocation() interpolates toward those targets
 *   using VInterpTo, producing smooth movement without frame-rate dependence.
 */
UCLASS()
class SPACESHOOTER_API APlayerPawn : public ABaseShip
{
	GENERATED_BODY()

public:
	APlayerPawn();

	// ~ APawn interface
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual float TakeDamage(float DamageAmount,
	                         const FDamageEvent& DamageEvent,
	                         AController* EventInstigator,
	                         AActor* DamageCauser) override;
	// ~ End APawn interface

	/** Grants the powered-up fire mode. Called by the PoweredUp pickup on collection. */
	void EnablePoweredUpFire();

	/** Grants one rocket salvo. Called by the Rocket pickup on collection. */
	void EnableRocketFire();

	/**
	 * Instantly restores Amount health. Called by the Health pickup on collection.
	 * Delegates to HealthComponent->Recover().
	 *
	 * @param Amount  Health to restore, in HP.
	 */
	void RecoverHealth(float Amount);

protected:
	// ~ AActor interface
	virtual void BeginPlay() override;
	// ~ End AActor interface

	/**
	 * Blueprint-implemented spawn animation. Interpolates the actor from ActorStartLocation
	 * to ActorTargetLocation while rotating the mesh from MeshStartRotator to MeshTargetRotator.
	 * Calls EnableMovement() at the end of the animation curve.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Movement")
	void ExecuteMeshAnimation(const FVector& ActorStartLocation,
	                          const FVector& ActorTargetLocation,
	                          const FRotator& MeshStartRotator,
	                          const FRotator& MeshTargetRotator);

private:
	/** Engine thruster particle effect. Attached to the root component. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UParticleSystemComponent> ThrusterParticleSystem;

	// ── Movement ──────────────────────────────────────────────────────────

#pragma region Movement

	/** Computes start/end locations and mesh rotations and fires ExecuteMeshAnimation(). */
	virtual void PlaySpawnAnimation() override;

	/**
	 * Input handler for the Move action (2D axis).
	 * Updates TargetActorVerticalLocation, TargetActorHorizontalLocation, and TargetMeshPitch
	 * each frame the input is active.
	 */
	void HandleMoveAction(const FInputActionValue& InputActionValue);

	/** Extends the base to also initialize the movement target locations. */
	virtual void EnableMovement() override;

	/** Vertical (Z-axis) movement speed in cm/s. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement",
	          meta = (AllowPrivateAccess = "true"))
	float VerticalSpeed{ 650.0f };

	/** Horizontal (Y-axis) movement speed in cm/s. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement",
	          meta = (AllowPrivateAccess = "true"))
	float HorizontalSpeed{ 650.0f };

	/**
	 * Interpolates actor location toward TargetActorVerticalLocation and
	 * TargetActorHorizontalLocation using VInterpTo (speed = 4).
	 * Uses SetActorLocation with sweep=true to respect collision boundaries.
	 */
	void UpdateActorLocation(float DeltaTime);

	/** Interpolation target for vertical movement. Updated by HandleMoveAction(). */
	FVector TargetActorVerticalLocation;

	/** Interpolation target for horizontal movement. Updated by HandleMoveAction(). */
	FVector TargetActorHorizontalLocation;

	/**
	 * Interpolates mesh pitch toward TargetMeshPitch and resets it to 0 after applying.
	 * This creates the visual tilt during vertical movement.
	 */
	void UpdateMeshRotation(float DeltaTime);

	/** Target pitch for the mesh in the current frame. Reset to 0 after each update. */
	float TargetMeshPitch{ 0.0f };

#pragma endregion Movement

	// ── Attack ────────────────────────────────────────────────────────────

#pragma region Attack

	/** Input handler for continuous primary fire (ETriggerEvent::Triggered). */
	void HandlePrimaryFireAction(const FInputActionValue& InputActionValue);

	/** Input handler for single rocket salvo (ETriggerEvent::Started). */
	void HandleRocketFireAction(const FInputActionValue& InputActionValue);

	/** True after collecting a PoweredUp pickup. Enables spread fire mode. */
	bool bEnablePoweredUpFire{ false };

	/** True after collecting a Rocket pickup. Consumed on the next rocket fire attempt. */
	bool bEnableRocketFire{ false };

#pragma endregion Attack

	// ── Input ─────────────────────────────────────────────────────────────

#pragma region Input

	/** Adds DefaultInputMappingContext to the Enhanced Input subsystem in BeginPlay(). */
	void InitInputMappingContext();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputMappingContext> DefaultInputMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> PrimaryFireAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UInputAction> RocketFireAction;

#pragma endregion Input

	// ── HUD ───────────────────────────────────────────────────────────────

#pragma region HUD

	/** Resolves UPlayerOverlay from APlayerHUD in BeginPlay(). */
	void InitPlayerOverlay();

	/** Updates the health bar in PlayerOverlay with the current health percentage. */
	void UpdatePlayerOverlay();

	/** Cached reference to the player's overlay widget. Resolved once in BeginPlay(). */
	TObjectPtr<class UPlayerOverlay> PlayerOverlay;

#pragma endregion HUD

	// ── Death ─────────────────────────────────────────────────────────────

#pragma region Death

	/** Overrides ABaseShip::Die() — player simply destroys self with no pickup spawn. */
	virtual void Die() override;

#pragma endregion Death
};
