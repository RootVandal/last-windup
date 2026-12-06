using UnrealBuildTool;
using System.Collections.Generic;

public class LastWindupEditorTarget : TargetRules
{
	public LastWindupEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("LastWindup");
	}
}
