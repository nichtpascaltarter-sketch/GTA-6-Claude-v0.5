using UnrealBuildTool;

// The editor with the game's modules: for the content scripts, for cooking and for test runs with -game
public class BorderlineEditorTarget : TargetRules
{
    public BorderlineEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.AddRange(new string[] { "Borderline", "BorderlineEditor" });
    }
}
