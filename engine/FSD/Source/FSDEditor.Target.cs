// Build the editor tool in the stock FSD script namespace.
using UnrealBuildTool;

public class FSDEditorTarget : TargetRules
{
    // Build the UE 4.27 target used for authoring and cooking.
    public FSDEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V2;
        ExtraModuleNames.Add("FSD");
    }
}
