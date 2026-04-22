#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pickup.generated.h"

/**
 * @enum EPickupType
 *
 * Defines the effect applied to the player on collection.
 */
UENUM(BlueprintType)
enum class EPickupType : uint8
{
	EPT_PoweredUp UMETA(DisplayName = "Powered Up Shot"),
	EPT_Rocket    UMETA(DisplayName = "Rocket Ammo"),
	EPT_Health    UMETA(DisplayName = "Health"),
};

/**
 * @class APickup
 *
 * A collectible item that floats toward the player and grants a buff on contact.
 *
 * Two-box collision architecture:
 *   - HomingBox (large): detects the player at range and locks onto them as the homing target.
 *   - ItemBox (small):   triggers the actual pickup effect when the player makes direct contact.
 *
 * Movement:
 *   - Before homing lock-on: travels along the Y-axis at DefaultSpeed (scrolling with the level).
 *   - After lock-on: lerps ProjectileMovement->Velocity toward the player at HomingSpeed,
 *     creating a smooth curved approach.
 *   - URotatingMovementComponent provides a constant spin for visual appeal.
 *
 * Design note: The ItemBox callback checks that HomingPlayer == OtherActor before applying
 * the effect. This prevents the pickup from being collected by any other actor that accidentally
 * overlaps the small box, and also ensures that the effect is only granted to the homed target.
 */
UCLASS()
class SPACESHOOTER_API APickup : public AActor
{
	GENERATED_BODY()

public:
	APickup();

	// ~ AActor interface
	virtual void Tick(float DeltaTime) override;
	// ~ End AActor interface

protected:
	// ~ AActor interface
	virtual void BeginPlay() override;
	// ~ End AActor interface

private:
	// ── Homing ────────────────────────────────────────────────────────────

#pragma region Homing

	/** Large detection volume. When the player enters, HomingPlayer is set and homing begins. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UBoxComponent> HomingBox;

	/** Sets HomingPlayer to the first APlayerPawn that enters HomingBox. */
	UFUNCTION()
	void OnHomingBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	                                      AActor* OtherActor,
	                                      UPrimitiveComponent* OtherComp,
	                                      int32 OtherBodyIndex,
	                                      bool bFromSweep,
	                                      const FHitResult& SweepResult);

	/** Returns true if a homing target has been acquired. */
	FORCEINLINE bool IsHoming() const { return IsValid(HomingPlayer); }

	/** The player being homed toward. Null until HomingBox overlap occurs. */
	TObjectPtr<class APlayerPawn> HomingPlayer;

#pragma endregion Homing

	// ── Item Box ──────────────────────────────────────────────────────────

#pragma region ItemBox

	/** Small contact volume. Triggers the pickup effect when the homed player overlaps it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UBoxComponent> ItemBox;

	/** Applies the pickup effect and destroys self when HomingPlayer touches ItemBox. */
	UFUNCTION()
	void OnItemBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	                                    AActor* OtherActor,
	                                    UPrimitiveComponent* OtherComp,
	                                    int32 OtherBodyIndex,
	                                    bool bFromSweep,
	                                    const FHitResult& SweepResult);

	/** Determines which buff is granted on collection. Set in Blueprint defaults. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	EPickupType PickupType{ EPickupType::EPT_PoweredUp };

#pragma endregion ItemBox

	/** Visual mesh. Collision disabled — collision boxes handle all detection. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UStaticMeshComponent> Mesh;

	/** Drives the pickup's velocity each frame (homing or default scroll). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UProjectileMovementComponent> ProjectileMovement;

	/** Provides continuous rotation for visual polish. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class URotatingMovementComponent> RotatingMovement;

	// ── Velocity ──────────────────────────────────────────────────────────

#pragma region Velocity

	/** Scroll speed along Y before homing lock-on. Negative = moves toward the player's side. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	float DefaultSpeed{ -1000.0f };

	/** Maximum homing speed after lock-on, in cm/s. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	float HomingSpeed{ 4000.0f };

	/** Sets ProjectileMovement velocity to the default scroll direction. */
	void SetDefaultVelocity();

	/** Lerps ProjectileMovement velocity toward HomingPlayer each tick. */
	void UpdateHomingVelocity();

#pragma endregion Velocity

	// ── Sound ─────────────────────────────────────────────────────────────

#pragma region Sound

	void PlayPickupSound();

	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TObjectPtr<class USoundBase> PickupSound;

#pragma endregion Sound
};
