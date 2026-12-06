#include "IntelligentViewport.h"

#include "Framework/Notifications/NotificationManager.h"
#include "Styling/AppStyle.h"
#include "ToolMenu.h"
#include "ToolMenus.h"
#include "Widgets/Notifications/SNotificationList.h"

#define LOCTEXT_NAMESPACE "IntelligentViewport"

DEFINE_LOG_CATEGORY_STATIC(LogIntelligentViewport, Log, All);

void FIntelligentViewportModule::StartupModule()
{
	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FIntelligentViewportModule::RegisterToolbar));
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
	FToolMenuEntry Entry = FToolMenuEntry::InitToolBarButton(
		TEXT("IntelligentViewportPrototype"),
		FUIAction(FExecuteAction::CreateStatic(&FIntelligentViewportModule::ShowPrototypeNotification)),
		LOCTEXT("PrototypeLabel", "Intelligent Viewport"),
		LOCTEXT("PrototypeTooltip", "Test the Intelligent Viewport toolbar extension. Shows a notification without changing the scene."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), TEXT("Icons.Info")));
	Entry.InsertPosition = FToolMenuInsert(TEXT("Transform"), EToolMenuInsertType::After);
	Toolbar->FindOrAddSection(TEXT("Left")).AddEntry(Entry);
}

void FIntelligentViewportModule::ShowPrototypeNotification()
{
	FNotificationInfo Info(LOCTEXT("PrototypeClicked", "Intelligent Viewport: toolbar button works."));
	Info.ExpireDuration = 3.0f;
	FSlateNotificationManager::Get().AddNotification(Info);
	UE_LOG(LogIntelligentViewport, Display, TEXT("Intelligent Viewport prototype button clicked."));
}

IMPLEMENT_MODULE(FIntelligentViewportModule, IntelligentViewport)

#undef LOCTEXT_NAMESPACE
