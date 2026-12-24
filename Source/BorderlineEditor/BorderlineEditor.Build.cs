using UnrealBuildTool;

// Helpers for the content scripts (Tools/content). Never part of the game.
public class BorderlineEditor : ModuleRules
{
    public BorderlineEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicIncludePaths.Add(ModuleDirectory);
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new string[] { "Borderline", "UnrealEd", "RenderCore" });
    }
}
