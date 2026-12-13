using UnrealBuildTool;
public class HSIIEditorTarget : TargetRules {
 public HSIIEditorTarget(TargetInfo Target):base(Target){Type=TargetType.Editor; DefaultBuildSettings=BuildSettingsVersion.Latest; ExtraModuleNames.Add("HSII");}
}
