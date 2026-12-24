using UnrealBuildTool;

// The game. An installed engine is already compiled, so nothing here may change how the engine itself is built: no other
// settings than these.
public class BorderlineTarget : TargetRules
{
    public BorderlineTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Borderline");
    }
}
