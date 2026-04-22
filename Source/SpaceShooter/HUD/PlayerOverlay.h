#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerOverlay.generated.h"

/**
 * @class UPlayerOverlay
 *
 * The root HUD widget for the player. Created and added to the viewport by APlayerHUD::BeginPlay().
 *
 * Currently owns a single child widget — UHealthBar — bound via BindWidget.
 * Additional HUD elements (score, weapon indicator, boss health bar) would be added here.
 *
 * APlayerPawn accesses the health bar each tick via GetHealthBar() to update the fill percentage.
 * Returning a reference (not a pointer) enforces that the caller has already validated
 * the widget exists via the ensureMsgf in InitPlayerOverlay().
 */
UCLASS()
class SPACESHOOTER_API UPlayerOverlay : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Returns a reference to the health bar widget.
	 * Caller must ensure HealthBar is valid — check() fires if the binding is missing.
	 *
	 * @return  Reference to UHealthBar for direct percent updates.
	 */
	UHealthBar& GetHealthBar();

private:
	/** Bound to the "HealthBar" widget in the Blueprint hierarchy. */
	UPROPERTY(meta = (BindWidget, AllowPrivateAccess = "true"))
	TObjectPtr<class UHealthBar> HealthBar;
};
