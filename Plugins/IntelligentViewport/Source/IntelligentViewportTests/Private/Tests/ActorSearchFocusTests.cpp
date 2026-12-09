#include "UI/SActorSearchPanel.h"

#include "Application/ThrottleManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Widgets/Input/SSearchBox.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
	FActorSearchFocusLifecycleTest,
	"IntelligentViewport.Search.FocusThrottleLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** @brief Enumerates independent cleanup and invalid-input regressions. */
void FActorSearchFocusLifecycleTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (const TCHAR* Case : { TEXT("NullItem"), TEXT("EmptyActor"), TEXT("Cancellation"), TEXT("Destruction"), TEXT("IndependentOwners"), TEXT("IdempotentCleanup") })
	{
		Names.Add(Case);
		Commands.Add(Case);
	}
}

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
	if (Parameters == TEXT("NullItem") || Parameters == TEXT("EmptyActor"))
	{
		TSharedPtr<FActorSearchResult> Item;
		if (Parameters == TEXT("EmptyActor"))
		{
			Item = MakeShared<FActorSearchResult>();
		}
		First->FocusActor(Item);
		TestFalse(TEXT("Invalid input acquires no exemption"), First->bFocusThrottleDisabled);
		TestFalse(TEXT("Invalid input creates no active timer"), First->FocusTimer.IsValid());
		TestEqual(TEXT("Invalid input preserves throttling"), Throttle.IsAllowingExpensiveTasks(), bBaseline);
		return true;
	}

	Throttle.DisableThrottle(true);
	First->bFocusThrottleDisabled = true;
	TestTrue(TEXT("A focus exemption allows engine updates"), Throttle.IsAllowingExpensiveTasks());

	if (Parameters == TEXT("Cancellation"))
	{
		TestTrue(TEXT("Missing viewport stops the timer"), First->UpdateFocusTransition(0.0, 0.0f) == EActiveTimerReturnType::Stop);
		TestFalse(TEXT("Cancellation releases the exemption"), First->bFocusThrottleDisabled);
	}
	else if (Parameters == TEXT("IdempotentCleanup"))
	{
		First->ReleaseFocusThrottle();
		First->ReleaseFocusThrottle();
		TestFalse(TEXT("Repeated release leaves ownership clear"), First->bFocusThrottleDisabled);
		First.Reset();
	}
	else if (Parameters == TEXT("Destruction"))
	{
		First.Reset();
	}
	else if (Parameters == TEXT("IndependentOwners"))
	{
		TSharedPtr<SActorSearchPanel> Second = SNew(SActorSearchPanel);
		Throttle.DisableThrottle(true);
		Second->bFocusThrottleDisabled = true;
		First->ReleaseFocusThrottle();
		First->ReleaseFocusThrottle();
		First.Reset();
		TestTrue(TEXT("First owner cleanup preserves the second exemption"), Throttle.IsAllowingExpensiveTasks());
		Second.Reset();
	}
	else
	{
		AddError(FString::Printf(TEXT("Unknown case: %s"), *Parameters));
		return false;
	}

	TestEqual(TEXT("Cleanup restores open-menu throttling"), Throttle.IsAllowingExpensiveTasks(), bBaseline);
	First.Reset();
	TestEqual(TEXT("Destruction after cleanup does not release twice"), Throttle.IsAllowingExpensiveTasks(), bBaseline);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FActorSearchStateTest,
	"IntelligentViewport.Search.RetainedStateAndClear",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** @brief Checks reopen refresh, delayed input, clear, and independent panel state. */
bool FActorSearchStateTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SActorSearchPanel> Panel = SNew(SActorSearchPanel);
	const TSharedRef<SActorSearchPanel> Other = SNew(SActorSearchPanel);
	Panel->Query.Field = EActorSearchField::ComponentName;
	Panel->Query.Match = EActorSearchMatch::Exact;
	Panel->SearchBox->SetText(FText::FromString(TEXT("Camera")));
	Panel->RefreshSearch();
	TestEqual(TEXT("Reopen reads the current input even before delayed notification"), Panel->Query.Text, FString(TEXT("Camera")));
	TestTrue(TEXT("Reopen preserves the field"), Panel->Query.Field == EActorSearchField::ComponentName);
	TestTrue(TEXT("Reopen preserves matching mode"), Panel->Query.Match == EActorSearchMatch::Exact);
	Panel->RefreshSearch();
	TestEqual(TEXT("Repeated reopen preserves the query"), Panel->Query.Text, FString(TEXT("Camera")));
	TestTrue(TEXT("Other panels keep independent queries"), Other->Query.Text.IsEmpty());
	TestTrue(TEXT("Other panels keep independent fields"), Other->Query.Field == EActorSearchField::All);
	Panel->Results.Add(MakeShared<FActorSearchResult>());
	Panel->ResultList->SetSelection(Panel->Results[0]);
	Panel->ClearSearch();
	TestTrue(TEXT("Clear empties visible input"), Panel->SearchBox->GetText().IsEmpty());
	TestTrue(TEXT("Clear empties the query"), Panel->Query.Text.IsEmpty());
	TestTrue(TEXT("Clear empties results"), Panel->Results.IsEmpty());
	TestEqual(TEXT("Clear removes selected rows"), Panel->ResultList->GetNumItemsSelected(), 0);
	TestTrue(TEXT("Clear preserves the field"), Panel->Query.Field == EActorSearchField::ComponentName);
	TestTrue(TEXT("Clear preserves matching mode"), Panel->Query.Match == EActorSearchMatch::Exact);
	Panel->RefreshSearch();
	TestTrue(TEXT("Reopen after clear does not restore the old query"), Panel->Query.Text.IsEmpty());
	Panel->ClearSearch();
	TestTrue(TEXT("Repeated clear is safe"), Panel->Results.IsEmpty());
	return true;
}

#endif
