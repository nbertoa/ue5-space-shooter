#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PlayerHUD.generated.h"

/**
 * @class APlayerHUD
 *
 * The HUD class for the SpaceShooter game. Responsible for creating and adding
 * UPlayerOverlay to the viewport during BeginPlay().
 *
 * APlayerPawn retrieves the overlay via GetPlayerOverlay() in its own BeginPlay()
 * to cache a reference for per-tick health bar updates.
 *
 * Design note: The HUD creates the overlay widget (not the PlayerPawn or the GameMode)
 * because widget lifetime is naturally tied to the HUD — when the HUD is destroyed,
 * the overlay should be destroyed too. The PlayerPawn only holds a non-owning reference.
 */
UCLASS()
class SPACESHOOTER_API APlayerHUD : public AHUD
{
	GENERATED_BODY()

public:
	/**
	 * Returns the player overlay widget created in BeginPlay().
	 * May be null if called before BeginPlay() completes.
	 */
	FORCEINLINE UPlayerOverlay* GetPlayerOverlay() const { return PlayerOverlay; }

protected:
	// ~ AHUD interface
	virtual void BeginPlay() override;
	// ~ End AHUD interface

private:
	/** The UPlayerOverlay subclass to instantiate. Must be set in the Blueprint defaults. */
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<class UPlayerOverlay> PlayerOverlayClass;

	/** The live overlay instance. Created in BeginPlay() and added to the viewport. */
	TObjectPtr<class UPlayerOverlay> PlayerOverlay;
};
