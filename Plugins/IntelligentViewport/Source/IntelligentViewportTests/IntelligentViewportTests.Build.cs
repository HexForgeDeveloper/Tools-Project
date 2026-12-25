using UnrealBuildTool;

/** @brief Keeps toolbar automation dependencies outside the production module. */
public class IntelligentViewportTests : ModuleRules
{
	/** @brief Configures module dependencies. @param Target Current editor build target. */
	public IntelligentViewportTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "IntelligentViewport", "LevelEditor", "Slate", "SlateCore", "ToolMenus"
		});
	}
}
