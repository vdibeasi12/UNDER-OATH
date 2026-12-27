using UnrealBuildTool;
using System.Collections.Generic;

public class UnderOathEditorTarget : TargetRules
{
	public UnderOathEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("UnderOath");
	}
}
