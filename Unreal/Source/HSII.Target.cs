using UnrealBuildTool;
public class HSIITarget : TargetRules {
 public HSIITarget(TargetInfo Target):base(Target){Type=TargetType.Game; DefaultBuildSettings=BuildSettingsVersion.Latest; ExtraModuleNames.Add("HSII");}
}
