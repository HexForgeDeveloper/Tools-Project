// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Tests/DataAssetManagerTestTypes.h"
#include "UI/SDataAssetManagerWidget.h"
#include "Misc/AutomationTest.h"
#include "Tests/DataAssetManagerTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDataAssetManagerWidgetLifecycleTest,
	"DataAssetManager.UI.Widget.ConstructReleaseAndReopen",
	DataAssetManagerFlags::Flags)

bool FDataAssetManagerWidgetLifecycleTest::RunTest(const FString& Parameters)
{
	// Releasing the only strong reference must release the real widget and its subscriptions.
	TWeakPtr<SDataAssetManagerWidget> ReleasedWidget;
	for (int32 Iteration = 0; Iteration < 2; ++Iteration)
	{
		{
			TSharedRef<SDataAssetManagerWidget> Widget = SNew(SDataAssetManagerWidget);
			ReleasedWidget = Widget;
		}
		TestFalse(TEXT("Manager can be destroyed before it is reopened"), ReleasedWidget.IsValid());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDataAssetManagerOpenWithoutSelectionTest,
	"DataAssetManager.UI.Widget.OpenWithoutSelection",
	DataAssetManagerFlags::Flags)

/** @brief Verifies that opening an asset with an empty selection is a safe no-op. */
bool FDataAssetManagerOpenWithoutSelectionTest::RunTest(const FString& Parameters)
{
	TSharedRef<SDataAssetManagerWidget> Manager = SNew(SDataAssetManagerWidget);

	const auto FindAssetList = [](auto&& Self, const TSharedRef<SWidget>& Widget) -> TSharedPtr<SListView<TSharedPtr<FAssetData>>>
	{
		// Slate records the full template spelling supplied to SAssignNew, not just SListView.
		const FString WidgetType = Widget->GetTypeAsString().Replace(TEXT(" "), TEXT(""));
		if (WidgetType == TEXT("SListView<TSharedPtr<FAssetData>>"))
		{
			return StaticCastSharedRef<SListView<TSharedPtr<FAssetData>>>(Widget);
		}

		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			if (auto List = Self(Self, Children->GetChildAt(Index)))
			{
				return List;
			}
		}

		return nullptr;
	};

	const auto AssetList = FindAssetList(FindAssetList, Manager);
	if (!TestTrue(TEXT("Asset list exists"), AssetList.IsValid()))
	{
		return false;
	}

	AssetList->ClearSelection();
	TestEqual(TEXT("Selection is empty"), AssetList->GetSelectedItems().Num(), 0);

	IDataAssetManagerInterface& Commands = *Manager;
	Commands.OpenSelectedDataAssetInEditor();

	TestEqual(TEXT("Opening without selection preserves the empty selection"), AssetList->GetSelectedItems().Num(), 0);

	return true;
}
IMPLEMENT_COMPLEX_AUTOMATION_TEST(FModifiedOnlyRefreshTest, "DataAssetManager.UI.Widget.ModifiedOnlyRefresh", DataAssetManagerFlags::Flags)

/** @brief Enumerates dirty/save transitions, scope filtering and destruction with pending work. */
void FModifiedOnlyRefreshTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (const TCHAR* Scenario : { TEXT("DirtyAndSave"), TEXT("ScopeAndDisabledFilter"), TEXT("ReleasePending") })
	{
		Names.Add(Scenario);
		Commands.Add(Scenario);
	}
}

/** @brief Uses real package events and saves; executes the deferred handler explicitly without requiring a visible window. */
bool FModifiedOnlyRefreshTest::RunTest(const FString& Parameters)
{
	using namespace DataAssetManagerTests;
	FScopedTestDataAsset Fixture(MakeUniqueAssetName(TEXT("ModifiedFilter")));
	FScopedTestDataAsset Outside(MakeUniqueAssetName(TEXT("OutsideModifiedFilter")));
	if (!TestNotNull(TEXT("Fixture exists"), Fixture.GetAsset()) || !TestTrue(TEXT("Baseline saves"), Fixture.Save())
		|| !TestNotNull(TEXT("Outside fixture exists"), Outside.GetAsset()) || !TestTrue(TEXT("Outside baseline saves"), Outside.Save()))
	{
		return false;
	}
	TSharedPtr<SDataAssetManagerWidget> Manager = SNew(SDataAssetManagerWidget);
	Manager->AssetManagerData.DataAssets = { Fixture.MakeSharedAssetData() };
	Manager->AssetManagerData.bShowModifiedOnly = true;
	Manager->UpdateFilteredAssetList();
	TestTrue(TEXT("Clean asset is initially hidden"), Manager->AssetManagerData.FilteredDataAssets.IsEmpty());

	if (Parameters == TEXT("ScopeAndDisabledFilter"))
	{
		Outside.GetAsset()->MarkPackageDirty();
		TestFalse(TEXT("Outside package does not schedule refresh"), Manager->bModifiedFilterRefreshPending);
		Manager->AssetManagerData.bShowModifiedOnly = false;
		Fixture.GetAsset()->MarkPackageDirty();
		TestFalse(TEXT("Disabled filter does not schedule refresh"), Manager->bModifiedFilterRefreshPending);
		return true;
	}

	Fixture.GetAsset()->MarkPackageDirty();
	TestTrue(TEXT("Dirty event queues a deferred refresh"), Manager->bModifiedFilterRefreshPending);
	TestTrue(TEXT("Event does not synchronously rebuild the list"), Manager->AssetManagerData.FilteredDataAssets.IsEmpty());
	if (Parameters == TEXT("ReleasePending"))
	{
		const TWeakPtr<SDataAssetManagerWidget> WeakManager = Manager;
		Manager.Reset();
		TestFalse(TEXT("Pending timer does not retain widget"), WeakManager.IsValid());
		TestTrue(TEXT("Saving after destruction remains safe"), Fixture.Save());
		return true;
	}

	TestTrue(TEXT("Deferred refresh stops after one invocation"), Manager->RefreshModifiedFilter(0.0, 0.0f) == EActiveTimerReturnType::Stop);
	TestEqual(TEXT("Dirty asset appears"), Manager->AssetManagerData.FilteredDataAssets.Num(), 1);
	TestFalse(TEXT("Pending state is cleared"), Manager->bModifiedFilterRefreshPending);
	if (!TestTrue(TEXT("Dirty asset saves"), Fixture.Save()))
	{
		return false;
	}
	TestTrue(TEXT("Save queues another deferred refresh"), Manager->bModifiedFilterRefreshPending);
	Manager->RefreshModifiedFilter(0.0, 0.0f);
	TestTrue(TEXT("Saved asset disappears"), Manager->AssetManagerData.FilteredDataAssets.IsEmpty());
	return true;
}

#endif
