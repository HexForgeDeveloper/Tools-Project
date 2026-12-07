#include "UI/SActorSearchPanel.h"

#include "Application/ThrottleManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FActorSearchFocusLifecycleTest,
	"IntelligentViewport.Search.FocusThrottleLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** @brief Verifies cancellation, destruction and independently owned throttle exemptions. */
bool FActorSearchFocusLifecycleTest::RunTest(const FString& Parameters)
{
	FSlateThrottleManager& Throttle = FSlateThrottleManager::Get();
	IConsoleVariable* AllowThrottling = IConsoleManager::Get().FindConsoleVariable(TEXT("Slate.bAllowThrottling"));
	if (!TestNotNull(TEXT("Slate throttling setting exists"), AllowThrottling)
		|| !TestTrue(TEXT("Throttling is enabled for this regression test"), AllowThrottling->GetInt() != 0))
	{
		return false;
	}

	FThrottleRequest MenuThrottle = Throttle.EnterResponsiveMode();
	ON_SCOPE_EXIT { Throttle.LeaveResponsiveMode(MenuThrottle); };
	const bool bBaseline = Throttle.IsAllowingExpensiveTasks();
	TestFalse(TEXT("The simulated open menu throttles viewport updates"), bBaseline);

	TSharedPtr<SActorSearchPanel> First = SNew(SActorSearchPanel);
	TSharedPtr<SActorSearchPanel> Second = SNew(SActorSearchPanel);
	First->FocusActor(nullptr);
	TestFalse(TEXT("An invalid actor and missing viewport acquire no exemption"), First->bFocusThrottleDisabled);

	// Model two concurrent transitions; each panel must release only its own exemption.
	Throttle.DisableThrottle(true);
	First->bFocusThrottleDisabled = true;
	Throttle.DisableThrottle(true);
	Second->bFocusThrottleDisabled = true;
	TestTrue(TEXT("Active focus transitions allow engine updates"), Throttle.IsAllowingExpensiveTasks());

	TestTrue(TEXT("Losing the source viewport stops the focus timer"),
		First->UpdateFocusTransition(0.0, 0.0f) == EActiveTimerReturnType::Stop);
	TestFalse(TEXT("Cancellation releases the first panel's exemption"), First->bFocusThrottleDisabled);
	First->ReleaseFocusThrottle();
	TestTrue(TEXT("Repeated cleanup preserves the second panel's exemption"), Throttle.IsAllowingExpensiveTasks());

	Second.Reset();
	TestEqual(TEXT("Destroying a panel restores the open menu's throttling"), Throttle.IsAllowingExpensiveTasks(), bBaseline);
	First.Reset();
	TestEqual(TEXT("Destruction after cancellation does not release twice"), Throttle.IsAllowingExpensiveTasks(), bBaseline);
	return true;
}

#endif
