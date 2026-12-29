#include "IntelligentViewport.h"
#include "ILevelEditor.h"
#include "LevelEditor.h"
#include "LevelEditorMenuContext.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "ToolMenu.h"
#include "ToolMenus.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FIntelligentViewportToolbarLifecycleTest,
	"IntelligentViewport.Toolbar.RegistrationAndCleanup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** @brief Verifies generated viewport controls, repeated registration, and owner cleanup. */
bool FIntelligentViewportToolbarLifecycleTest::RunTest(const FString& Parameters)
{
	FLevelEditorModule& LevelEditorModule = FModuleManager::LoadModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));
	const TSharedPtr<ILevelEditor> LevelEditor = LevelEditorModule.GetFirstLevelEditor();
	const TSharedPtr<SLevelViewport> Viewport = LevelEditor ? LevelEditor->GetActiveViewportInterface() : nullptr;
	if (!TestTrue(TEXT("A Level Editor viewport is available"), Viewport.IsValid()))
	{
		return false;
	}

	FIntelligentViewportModule& LiveModule = FModuleManager::LoadModuleChecked<FIntelligentViewportModule>(TEXT("IntelligentViewport"));
	FIntelligentViewportModule TestModule;
	UToolMenus* Menus = UToolMenus::Get();
	Menus->UnregisterOwner(&LiveModule);
	ON_SCOPE_EXIT
	{
		TestModule.ShutdownModule();
		LiveModule.RegisterToolbar();
	};

	const FName ToolbarName(TEXT("LevelEditor.ViewportToolbar"));
	const FName SearchName(TEXT("IntelligentViewportSearchButton"));
	const FName PickerName(TEXT("IntelligentViewportComponentPicker"));
	FToolMenuContext Context;
	ULevelViewportContext* ViewportContext = NewObject<ULevelViewportContext>();
	ViewportContext->LevelViewport = Viewport;
	Context.AddObject(ViewportContext);

	/** @brief Counts generated entries, rather than the dynamic callback that produces them. */
	const auto VerifyButtons = [&](const TCHAR* Phase, int32 ExpectedCount)
	{
		UToolMenu* Toolbar = Menus->GenerateMenu(ToolbarName, Context);
		if (!TestNotNull(TEXT("Viewport toolbar can be generated"), Toolbar))
		{
			return;
		}

		const FToolMenuSection* Left = Toolbar->FindSection(TEXT("Left"));
		int32 SearchCount = 0;
		int32 PickerCount = 0;
		if (Left)
		{
			for (const FToolMenuEntry& Entry : Left->Blocks)
			{
				if (Entry.Name == SearchName)
				{
					++SearchCount;
					TestTrue(TEXT("Search Actors is a combo button"), Entry.Type == EMultiBlockType::ToolBarComboButton);
				}
				else if (Entry.Name == PickerName)
				{
					++PickerCount;
					TestTrue(TEXT("Component Picker is a toolbar button"), Entry.Type == EMultiBlockType::ToolBarButton);
				}
			}
		}

		TestEqual(FString::Printf(TEXT("%s: Search Actors count in Left section"), Phase), SearchCount, ExpectedCount);
		TestEqual(FString::Printf(TEXT("%s: Component Picker count in Left section"), Phase), PickerCount, ExpectedCount);
	};

	TestModule.RegisterToolbar();
	VerifyButtons(TEXT("Registration"), 1);
	TestModule.RegisterToolbar();
	VerifyButtons(TEXT("Repeated registration"), 1);
	TestModule.ShutdownModule();
	VerifyButtons(TEXT("Shutdown"), 0);
	TestModule.ShutdownModule();
	VerifyButtons(TEXT("Repeated shutdown"), 0);
	TestModule.RegisterToolbar();
	VerifyButtons(TEXT("Registration after shutdown"), 1);
	return true;
}

#endif
