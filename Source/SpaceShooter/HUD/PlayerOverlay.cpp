#include "HUD/PlayerOverlay.h"

#include "HUD/HealthBar.h"
#include "Utils/DebugHelper.h"

UHealthBar& UPlayerOverlay::GetHealthBar()
{
	// check() rather than ensureMsgf: a missing HealthBar binding is a hard setup error,
	// not a recoverable runtime condition. The Blueprint must have the widget bound.
	check(IsValid(HealthBar));

	return *HealthBar;
}
