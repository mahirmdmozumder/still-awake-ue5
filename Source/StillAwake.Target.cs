using UnrealBuildTool;

public class StillAwakeTarget : TargetRules
{
	public StillAwakeTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("StillAwake");
	}
}