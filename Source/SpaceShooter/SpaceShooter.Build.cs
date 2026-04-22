// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SpaceShooter : ModuleRules
{
	public SpaceShooter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"EnhancedInput",  // UInputAction, UInputMappingContext, UEnhancedInputComponent
			"InputCore",      // EKeys
			"UMG",            // UUserWidget, UProgressBar (HealthBar, PlayerOverlay)
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
