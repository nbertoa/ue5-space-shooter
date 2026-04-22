#include "HUD/HealthBar.h"

#include "Components/ProgressBar.h"
#include "Utils/DebugHelper.h"

void UHealthBar::SetHealthPercent(const float Percent)
{
	if (!ensureMsgf(IsValid(HealthProgressBar),
	                TEXT("UHealthBar: HealthProgressBar binding is missing — check the Widget Blueprint.")))
	{
		return;
	}

	HealthProgressBar->SetPercent(Percent);
}
