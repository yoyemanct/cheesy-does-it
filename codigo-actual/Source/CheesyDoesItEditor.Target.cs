using UnrealBuildTool;

public class CheesyDoesItEditorTarget : TargetRules
{
	public CheesyDoesItEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("CheesyDoesIt");
	}
}
