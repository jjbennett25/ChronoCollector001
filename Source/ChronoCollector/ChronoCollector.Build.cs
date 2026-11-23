// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ChronoCollector : ModuleRules
{
	public ChronoCollector(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"UMG",
			"Niagara",
			"AIModule",
			"GameplayTasks",
			"NavigationSystem",
			"ProceduralMeshComponent"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}