#include "Utils/DebugHelper.h"

// Define the custom log category declared in the header.
// All SpaceShooter systems must route their logs through LogSpaceShooter — never LogTemp.
DEFINE_LOG_CATEGORY(LogSpaceShooter);

namespace DebugHelper
{

void Print(const FString& Msg, const FColor& Color, const int32 Key)
{
	// GEngine can be null in headless/commandlet contexts — always guard before use.
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(Key, 6.0f, Color, Msg);
	}

	UE_LOG(LogSpaceShooter, Warning, TEXT("%s"), *Msg);
}

} // namespace DebugHelper
