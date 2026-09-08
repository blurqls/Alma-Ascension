// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class CodeNeonForge : ModuleRules
{
	public CodeNeonForge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] { 
			"Core", 
			"CoreUObject", 
			"Engine", 
			"InputCore", 
			"EnhancedInput", 
			"GameplayAbilities", 
			"GameplayTags", 
			"GameplayTasks", 
			"HTTP", 
			"Json", 
			"JsonUtilities",
			"Niagara",
			"UMG",
			"AIModule",
			"Paper2D",
			"PaperZD"
		});
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		PrivateDependencyModuleNames.AddRange(new string[] { "OnlineSubsystem", "OnlineSubsystemUtils" });
	}
}
