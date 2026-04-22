#pragma once

#include "CoreMinimal.h"
#include "Player/BaseShip.h"
#include "BaseEnemy.generated.h"

/**
 * @enum EEnemyType
 *
 * Determines the firing pattern used by an enemy each tick.
 */
UENUM(BlueprintType)
enum class EEnemyType : uint8
{
	EET_NoShooter     UMETA(DisplayName = "No Shooter"),
	EET_SingleShot    UMETA(DisplayName = "Single Shot"),
	EET_MultipleShots UMETA(DisplayName = "Multiple Shots"),
};

/**
 * @class ABaseEnemy
 *
 * Base class for all enemy ships. Extends ABaseShip with:
 *
 *   - Vertical oscillation: MovementSpeed and MovementDirection are randomized in BeginPlay().
 *     When BoxCollision blocks against a WorldStatic boundary, OnBoxCollisionHit() flips
 *     MovementDirection, creating a continuous bounce between level walls.
 *
 *   - Firing: Fire() is called every tick once movement is enabled. Pattern is controlled by EnemyType.
 *
 *   - Sweep-in spawn animation: PlaySpawnAnimation() computes a random Y sweep distance and calls
 *     ExecuteSpawnAnimation() (BlueprintImplementableEvent). The BP calls EnableMovement() at the end.
 *
 *   - Ramming: OnBoxCollisionBeginOverlap() applies 50 HP damage to APlayerPawn on body contact.
 *
 *   - Death: Die() notifies ASpaceShooterGameMode, calls Super::Die() (sound + particles),
 *     spawns a random pickup via UPickupHandlerComponent, then destroys self.
 */
UCLASS()
class SPACESHOOTER_API ABaseEnemy : public ABaseShip
{
	GENERATED_BODY()

public:
	ABaseEnemy();

	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount,
	                         const FDamageEvent& DamageEvent,
	                         AController* EventInstigator,
	                         AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;

	/** Applies 50 HP ramming damage to APlayerPawn on body contact. */
	virtual void OnBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	                                        AActor* OtherActor,
	                                        UPrimitiveComponent* OtherComp,
	                                        int32 OtherBodyIndex,
	                                        bool bFromSweep,
	                                        const FHitResult& SweepResult) override;

	/** Flips MovementDirection when BoxCollision blocks against a WorldStatic boundary. */
	UFUNCTION()
	void OnBoxCollisionHit(UPrimitiveComponent* HitComponent,
	                       AActor* OtherActor,
	                       UPrimitiveComponent* OtherComp,
	                       FVector NormalImpulse,
	                       const FHitResult& Hit);

#pragma region Death
	virtual void Die() override;
#pragma endregion Death

#pragma region Movement
	virtual void PlaySpawnAnimation() override;

	/** Blueprint-implemented sweep-in animation. Calls EnableMovement() at the end. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Movement")
	void ExecuteSpawnAnimation(const FVector& ActorStartLocation,
	                           const FVector& ActorTargetLocation);

	/** Advances position along Z each tick using sweep, triggering OnBoxCollisionHit on walls. */
	void UpdateLocation(float DeltaTime);

	/** Speed in cm/s. Randomized in [500, 1000] in BeginPlay(). */
	float MovementSpeed{ 0.0f };

	/** +1.0 or -1.0. Flipped by OnBoxCollisionHit() on boundary contact. */
	float MovementDirection{ 1.0f };
#pragma endregion Movement

#pragma region Pickup
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UPickupHandlerComponent> PickupHandler;
#pragma endregion Pickup

#pragma region Attack
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings",
	          meta = (AllowPrivateAccess = "true"))
	EEnemyType EnemyType{ EEnemyType::EET_NoShooter };

	/** Secondary spawn point for EET_MultipleShots enemies. Attached to Mesh. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack",
	          meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class USceneComponent> SecondaryProjectileSpawnPoint;

	void Fire();
#pragma endregion Attack
};
