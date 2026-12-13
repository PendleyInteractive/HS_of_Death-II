using UnrealBuildTool;
public class HSII:ModuleRules {
 public HSII(ReadOnlyTargetRules Target):base(Target){
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","EnhancedInput","UMG","Slate","SlateCore"});
 }
}
