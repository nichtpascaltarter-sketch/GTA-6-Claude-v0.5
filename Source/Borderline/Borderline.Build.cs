using System.IO;
using UnrealBuildTool;

public class Borderline : ModuleRules
{
    public Borderline(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;   // two plain files of Core/ may use the same names

        PublicIncludePaths.Add(ModuleDirectory);   // "World/BLSky.h"
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });
        PrivateDependencyModuleNames.AddRange(new string[] { "ApplicationCore", "Json", "RenderCore", "RHI" });

        // The game's rules: plain C++ in Core/, outside Source/, tested without Unreal. Rules/Core_<name>.cpp compiles each file.
        string Rules = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "Core"));
        PrivateIncludePaths.Add(Path.Combine(Rules, "include"));
        foreach (string Folder in new string[] { "include", "src" })
        {
            foreach (string Name in Directory.GetFiles(Path.Combine(Rules, Folder), "*", SearchOption.AllDirectories))
            {
                ExternalDependencies.Add(Name);
            }
        }
    }
}
