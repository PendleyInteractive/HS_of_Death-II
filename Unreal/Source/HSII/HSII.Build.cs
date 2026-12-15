using UnrealBuildTool;
public class HSII:ModuleRules {
 public HSII(ReadOnlyTargetRules Target):base(Target){
 if(Target.bBuildEditor) PrivateDependencyModuleNames.Add("UnrealEd");
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","EnhancedInput","Json","UMG","Slate","SlateCore","AssetRegistry"});
 }
}
