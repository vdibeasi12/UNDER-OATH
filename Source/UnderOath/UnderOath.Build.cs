using UnrealBuildTool;

public class UnderOath : ModuleRules
{
	public UnderOath(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Sources are grouped by system folder and included from the module
		// root, for example "Core/UOGameInstance.h".
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Json",
			"Slate",
			"SlateCore"
		});
	}
}
