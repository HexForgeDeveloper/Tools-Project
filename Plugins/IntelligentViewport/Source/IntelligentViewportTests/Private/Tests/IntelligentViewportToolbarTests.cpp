#include "IntelligentViewport.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "ToolMenu.h"
#include "ToolMenus.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FIntelligentViewportToolbarLifecycleTest,
	"IntelligentViewport.Toolbar.RegistrationAndCleanup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** @brief Checks the real toolbar entry, insertion anchor and owner cleanup without opening UI. */
bool FIntelligentViewportToolbarLifecycleTest::RunTest(const FString& Parameters)
{
	FIntelligentViewportModule& LiveModule = FModuleManager::LoadModuleChecked<FIntelligentViewportModule>(TEXT("IntelligentViewport"));
	FIntelligentViewportModule TestModule;
	ON_SCOPE_EXIT
	{
		TestModule.ShutdownModule();
		LiveModule.RegisterToolbar();
	};

	UToolMenus* Menus = UToolMenus::Get();
	Menus->UnregisterOwner(&LiveModule);
	TestModule.RegisterToolbar();
	UToolMenu* Toolbar = Menus->FindMenu(TEXT("LevelEditor.ViewportToolbar"));
	if (!TestNotNull(TEXT("Viewport toolbar extension exists"), Toolbar))
	{
		return false;
	}
	const auto FindEntry = [Toolbar]() -> FToolMenuEntry*
	{
		FToolMenuSection* Section = Toolbar->FindSection(TEXT("Left"));
		return Section ? Section->FindEntry(TEXT("IntelligentViewportPrototype")) : nullptr;
	};
	FToolMenuEntry* Entry = FindEntry();
	if (!TestNotNull(TEXT("Prototype is in the left toolbar section"), Entry))
	{
		return false;
	}
	TestTrue(TEXT("Entry is a toolbar button"), Entry->Type == EMultiBlockType::ToolBarButton);
	TestFalse(TEXT("Label is present"), Entry->Label.Get().IsEmpty());
	TestFalse(TEXT("Tooltip is present"), Entry->ToolTip.Get().IsEmpty());
	TestTrue(TEXT("Button follows Transform"), Entry->InsertPosition == FToolMenuInsert(TEXT("Transform"), EToolMenuInsertType::After));
	TestModule.RegisterToolbar();
	int32 Count = 0;
	for (const FToolMenuSection& Section : Toolbar->Sections)
	{
		for (const FToolMenuEntry& Block : Section.Blocks)
		{
			Count += Block.Name == TEXT("IntelligentViewportPrototype") ? 1 : 0;
		}
	}
	TestEqual(TEXT("Repeated registration does not duplicate the button"), Count, 1);
	TestModule.ShutdownModule();
	TestNull(TEXT("Shutdown removes the button"), FindEntry());
	TestModule.ShutdownModule();
	TestModule.RegisterToolbar();
	TestNotNull(TEXT("Button can be registered after shutdown"), FindEntry());
	return true;
}

#endif
