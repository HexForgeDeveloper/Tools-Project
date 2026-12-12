#include "IntelligentViewport.h"

#include "Framework/Application/SlateApplication.h"
#include "Styling/AppStyle.h"
#include "ToolMenu.h"
#include "ToolMenus.h"
#include "LevelEditorMenuContext.h"
#include "SLevelViewport.h"
#include "UI/SActorSearchPanel.h"
#include "UI/SComponentPicker.h"

#define LOCTEXT_NAMESPACE "IntelligentViewport"

DEFINE_LOG_CATEGORY_STATIC(LogIntelligentViewport, Log, All);

void FIntelligentViewportModule::StartupModule()
{
	UToolMenus::RegisterStartupCallback( FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FIntelligentViewportModule::RegisterToolbar));
}

void FIntelligentViewportModule::ShutdownModule()
{
	if (ComponentPicker)
	{
		ComponentPicker->Deactivate();
		ComponentPicker.Reset();
	}

	UToolMenus::UnRegisterStartupCallback(this);
	if (UToolMenus* Menus = UToolMenus::TryGet())
	{
		Menus->UnregisterOwner(this);
	}
}

void FIntelligentViewportModule::RegisterToolbar()
{
	FToolMenuOwnerScoped Owner(this);

	UToolMenu* Toolbar = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.ViewportToolbar"));

	Toolbar->FindOrAddSection(TEXT("Left"))
		.AddDynamicEntry(TEXT("IntelligentViewportSearch"),
			FNewToolMenuSectionDelegate::CreateLambda([this](FToolMenuSection& Section)
				{
				const TSharedPtr<SLevelViewport> Viewport = ULevelViewportContext::GetLevelViewport(Section);

				if (!Viewport.IsValid())
				{
					return;
				}

				const TWeakPtr<SLevelViewport> WeakViewport = Viewport;
				const TSharedRef<SActorSearchPanel> SearchPanel = SNew(SActorSearchPanel)
					.Viewport(WeakViewport);

				FToolMenuEntry Entry = FToolMenuEntry::InitComboButton(
					TEXT("IntelligentViewportSearchButton"),
					FUIAction(),
					FNewToolMenuChoice(
						FOnGetContent::CreateLambda(
							[SearchPanel]() -> TSharedRef<SWidget>
							{
								SearchPanel->RefreshSearch();
								return SearchPanel;
							})),
					LOCTEXT("SearchLabel", "Search Actors"),
					LOCTEXT(
						"SearchToolbarTooltip",
						"Find loaded actors by name, tag, component or material."),
					FSlateIcon(
						FAppStyle::GetAppStyleSetName(),
						TEXT("Icons.Search")));

				Entry.InsertPosition = FToolMenuInsert(
					TEXT("Transform"),
					EToolMenuInsertType::After);

				Section.AddEntry(Entry);

				FToolMenuEntry PickerEntry = FToolMenuEntry::InitToolBarButton(
					TEXT("IntelligentViewportComponentPicker"),
					FUIAction(
						FExecuteAction::CreateRaw(this, &FIntelligentViewportModule::ToggleComponentPicker, WeakViewport),
						FCanExecuteAction(),
						FIsActionChecked::CreateLambda([this, WeakViewport]
						{
							return ComponentPicker && ComponentPicker->IsActiveIn(WeakViewport.Pin());
						})),
					LOCTEXT("PickerLabel", "Component Picker"),
					LOCTEXT("PickerTooltip", "Inspect the component under the cursor in this viewport."),
					FSlateIcon(FAppStyle::GetAppStyleSetName(), TEXT("Icons.EyeDropper")),
					EUserInterfaceActionType::ToggleButton);
				PickerEntry.InsertPosition = FToolMenuInsert(Entry.Name, EToolMenuInsertType::After);
				Section.AddEntry(PickerEntry);
			}));
}

void FIntelligentViewportModule::ToggleComponentPicker(TWeakPtr<SLevelViewport> WeakViewport)
{
	const TSharedPtr<SLevelViewport> Viewport = WeakViewport.Pin();
	const bool bWasActive = ComponentPicker && ComponentPicker->IsActiveIn(Viewport);
	if (ComponentPicker)
	{
		ComponentPicker->Deactivate();
		ComponentPicker.Reset();
	}
	if (!Viewport || bWasActive)
	{
		return;
	}

	// clang-format off
	ComponentPicker = SNew(SComponentPicker)
	.Viewport(WeakViewport);
	// clang-format on
	Viewport->AddOverlayWidget(ComponentPicker.ToSharedRef());
	FSlateApplication::Get().SetKeyboardFocus(ComponentPicker);
}

IMPLEMENT_MODULE(FIntelligentViewportModule, IntelligentViewport)

#undef LOCTEXT_NAMESPACE
