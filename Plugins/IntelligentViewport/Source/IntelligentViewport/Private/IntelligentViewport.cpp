#include "IntelligentViewport.h"

#include "Framework/Notifications/NotificationManager.h"
#include "Styling/AppStyle.h"
#include "ToolMenu.h"
#include "ToolMenus.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "LevelEditorMenuContext.h"
#include "SLevelViewport.h"
#include "UI/SActorSearchPanel.h"

#define LOCTEXT_NAMESPACE "IntelligentViewport"

DEFINE_LOG_CATEGORY_STATIC(LogIntelligentViewport, Log, All);

void FIntelligentViewportModule::StartupModule()
{
	UToolMenus::RegisterStartupCallback( FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FIntelligentViewportModule::RegisterToolbar));
}

void FIntelligentViewportModule::ShutdownModule()
{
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
			FNewToolMenuSectionDelegate::CreateLambda([](FToolMenuSection& Section)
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

				Section.AddEntry(Entry); }));
}

IMPLEMENT_MODULE(FIntelligentViewportModule, IntelligentViewport)

#undef LOCTEXT_NAMESPACE
