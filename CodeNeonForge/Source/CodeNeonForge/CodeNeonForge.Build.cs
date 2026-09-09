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

		// Steamworks SDK 직접 호출(업적 SetAchievement/StoreStats)용. Win64 에서만 연결.
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			AddEngineThirdPartyPrivateStaticDependencies(Target, "Steamworks");
			PublicDefinitions.Add("CNF_WITH_STEAM_DIRECT=1");
		}
		else
		{
			PublicDefinitions.Add("CNF_WITH_STEAM_DIRECT=0");
		}
	}
}
