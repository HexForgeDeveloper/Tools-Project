// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Tests/DataAssetManagerTestTypes.h"
#include "UI/SDataAssetManagerWidget.h"
#include "Misc/AutomationTest.h"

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
#endif
