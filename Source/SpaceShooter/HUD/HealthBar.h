#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HealthBar.generated.h"

/**
 * @class UHealthBar
 *
 * A UMG widget that wraps a UProgressBar to display the ship's current health percentage.
 *
 * Bound to the Blueprint widget hierarchy via the BindWidget meta tag — the UProgressBar
 * named "HealthProgressBar" must exist in the Widget Blueprint's hierarchy or the editor
 * will report a binding error at compile time.
 *
 * Called each tick from UPlayerOverlay::UpdateHealthBar() via APlayerPawn::UpdatePlayerOverlay().
 */
UCLASS()
class SPACESHOOTER_API UHealthBar : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Updates the progress bar fill percentage.
	 *
	 * @param Percent  Value in [0, 1] where 1 = full health and 0 = dead.
	 */
	void SetHealthPercent(float Percent);

private:
	/** Bound to the "HealthProgressBar" widget in the Blueprint hierarchy. */
	UPROPERTY(meta = (BindWidget, AllowPrivateAccess = "true"))
	TObjectPtr<class UProgressBar> HealthProgressBar;
};
