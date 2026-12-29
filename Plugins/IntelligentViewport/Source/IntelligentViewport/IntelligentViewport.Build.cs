using UnrealBuildTool;

/** @brief Builds the editor-only Level Viewport toolbar prototype. */
public class IntelligentViewport : ModuleRules
{
    /** @brief Configures module dependencies. @param Target Current editor build target. */
    public IntelligentViewport(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.Add("Core");
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "CoreUObject",
            "Engine",
            "UnrealEd",
            "LevelEditor",
            "Slate",
            "SlateCore",
            "ToolMenus",
            "InputCore",
            "PropertyEditor",
        });
    }
}
