using UnrealBuildTool;
using System.Collections.Generic;

public class UnderOathTarget : TargetRules
{
	public UnderOathTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("UnderOath");
	}
}
