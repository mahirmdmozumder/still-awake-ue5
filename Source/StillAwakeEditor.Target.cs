using UnrealBuildTool;

public class StillAwakeEditorTarget : TargetRules
{
	public StillAwakeEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("StillAwake");
	}
}