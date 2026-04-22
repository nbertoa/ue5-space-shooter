#pragma once

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"

/** Custom log category for all SpaceShooter game systems. Never use LogTemp in this project. */
DECLARE_LOG_CATEGORY_EXTERN(LogSpaceShooter, Log, All);

/**
 * @namespace DebugHelper
 *
 * Stateless utility functions for on-screen debug messages and Output Log tracing.
 * These are free functions in a namespace — no state, no UObject lifetime requirements,
 * callable from anywhere including non-UObject contexts.
 */
namespace DebugHelper
{
	/**
	 * Prints a message to both the viewport overlay and the Output Log.
	 *
	 * @param Msg    The message to display.
	 * @param Color  The color of the on-screen text. Defaults to a random color.
	 * @param Key    Message key. Use -1 to always append a new line;
	 *               use a fixed value to overwrite a previous message with the same key.
	 */
	void Print(const FString& Msg,
	           const FColor& Color = FColor::MakeRandomColor(),
	           int32 Key = -1);
}
