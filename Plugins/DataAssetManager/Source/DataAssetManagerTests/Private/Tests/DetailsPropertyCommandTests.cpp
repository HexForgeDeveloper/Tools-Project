// Copyright (c) 2026 DimAlek. All Rights Reserved.
#include "Tests/DataAssetManagerTestHelpers.h"
#include "Customization/DataAssetDetailsExtensionHandler.h"
#include "IPropertyRowGenerator.h"
#include "IDetailTreeNode.h"
#include "PropertyHandle.h"
#include "PropertyEditorModule.h"
#include "Editor.h"
#include "DeveloperSettings/DataAssetManagerSettings.h"
#include "Misc/ScopeExit.h"

namespace
{
	/** @brief Locates a real editor property handle without mocking the Details panel. */
	TSharedPtr<IPropertyHandle> FindHandle(const TArray<TSharedRef<IDetailTreeNode>>& Nodes, FName Name)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			if (Handle && Handle->GetProperty() && Handle->GetProperty()->GetFName() == Name)
			{
				return Handle;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children);
			if (TSharedPtr<IPropertyHandle> Found = FindHandle(Children, Name))
			{
				return Found;
			}
		}
		return nullptr;
	}
} // namespace

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDetailsRandomRangeStateTest, "DataAssetManager.Integration.Details.RandomRangeState", DataAssetManagerFlags::Flags)

/** @brief Enumerates independent expansion, shared overrides, live defaults, reset and metadata precedence. */
void FDetailsRandomRangeStateTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (const TCHAR* Scenario : { TEXT("ExpansionIsolation"), TEXT("SharedRange"), TEXT("LiveDefaults"), TEXT("ResetLiveDefaults"), TEXT("ClampMetadata") })
	{
		Names.Add(Scenario);
		Commands.Add(Scenario);
	}
}

/** @brief Exercises production state handling with distinct real asset handles and restores settings without saving configuration. */
bool FDetailsRandomRangeStateTest::RunTest(const FString& Parameters)
{
	using namespace DataAssetManagerTests;
	FScopedTestDataAsset First(MakeUniqueAssetName(TEXT("RangeFirst")));
	FScopedTestDataAsset Second(MakeUniqueAssetName(TEXT("RangeSecond")));
	if (!TestNotNull(TEXT("First asset exists"), First.GetAsset()) || !TestNotNull(TEXT("Second asset exists"), Second.GetAsset()))
	{
		return false;
	}

	UDataAssetManagerSettings* Settings = GetMutableDefault<UDataAssetManagerSettings>();
	const int32 OriginalMin = Settings->RandomIntegerClampMin;
	const int32 OriginalMax = Settings->RandomIntegerClampMax;
	ON_SCOPE_EXIT
	{
		Settings->RandomIntegerClampMin = OriginalMin;
		Settings->RandomIntegerClampMax = OriginalMax;
	};
	Settings->RandomIntegerClampMin = 10;
	Settings->RandomIntegerClampMax = 20;

	FPropertyEditorModule& Module = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	const TSharedRef<IPropertyRowGenerator> FirstGenerator = Module.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	const TSharedRef<IPropertyRowGenerator> SecondGenerator = Module.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	FirstGenerator->SetObjects({ First.GetAsset() });
	SecondGenerator->SetObjects({ Second.GetAsset() });
	const TSharedPtr<IPropertyHandle> FirstHandle = FindHandle(FirstGenerator->GetRootTreeNodes(), TEXT("TestProperty"));
	const TSharedPtr<IPropertyHandle> SecondHandle = FindHandle(SecondGenerator->GetRootTreeNodes(), TEXT("TestProperty"));
	const TSharedPtr<IPropertyHandle> OtherProperty = FindHandle(FirstGenerator->GetRootTreeNodes(), TEXT("WideValue"));
	if (!FirstHandle || !SecondHandle || !OtherProperty)
	{
		AddError(TEXT("Real numeric property handles are unavailable"));
		return false;
	}

	FDataAssetDetailsExtensionHandler Handler;
	if (Parameters == TEXT("ExpansionIsolation"))
	{
		TestFalse(TEXT("First asset starts collapsed"), Handler.IsRandomRangeExpanded(FirstHandle));
		TestFalse(TEXT("Second asset starts collapsed"), Handler.IsRandomRangeExpanded(SecondHandle));
		Handler.ToggleRandomRangeExpanded(FirstHandle);
		TestTrue(TEXT("First asset expands"), Handler.IsRandomRangeExpanded(FirstHandle));
		TestFalse(TEXT("Second asset remains collapsed"), Handler.IsRandomRangeExpanded(SecondHandle));
		TestFalse(TEXT("Other property remains collapsed"), Handler.IsRandomRangeExpanded(OtherProperty));
		Handler.ToggleRandomRangeExpanded(SecondHandle);
		Handler.ToggleRandomRangeExpanded(FirstHandle);
		TestFalse(TEXT("First asset collapses independently"), Handler.IsRandomRangeExpanded(FirstHandle));
		TestTrue(TEXT("Second asset remains expanded"), Handler.IsRandomRangeExpanded(SecondHandle));
		return true;
	}

	const auto CheckRange = [this, &Handler](const TSharedPtr<IPropertyHandle>& Handle, double ExpectedMin, double ExpectedMax)
	{
		const auto Range = Handler.GetOrCreateRandomNumericRange(Handle);
		TestEqual(TEXT("Effective minimum matches"), Range.Min, ExpectedMin);
		TestEqual(TEXT("Effective maximum matches"), Range.Max, ExpectedMax);
	};
	CheckRange(FirstHandle, 10.0, 20.0);
	if (Parameters == TEXT("LiveDefaults"))
	{
		Settings->RandomIntegerClampMin = 30;
		Settings->RandomIntegerClampMax = 40;
		CheckRange(FirstHandle, 30.0, 40.0);
		CheckRange(SecondHandle, 30.0, 40.0);
		TestFalse(TEXT("Reading defaults never creates an override"), Handler.HasRandomNumericRangeOverride(FirstHandle));
		return true;
	}
	if (Parameters == TEXT("ClampMetadata"))
	{
		FirstHandle->SetInstanceMetaData(TEXT("ClampMin"), TEXT("2"));
		FirstHandle->SetInstanceMetaData(TEXT("ClampMax"), TEXT("8"));
		CheckRange(FirstHandle, 2.0, 8.0);
		Handler.SetRandomNumericRangeMin(FirstHandle, 3.0);
		Handler.ResetRandomNumericRange(FirstHandle);
		Settings->RandomIntegerClampMin = 100;
		Settings->RandomIntegerClampMax = 200;
		CheckRange(FirstHandle, 2.0, 8.0);
		return true;
	}

	Handler.SetRandomNumericRangeMin(FirstHandle, 12.0);
	Handler.SetRandomNumericRangeMax(FirstHandle, 18.0);
	TestTrue(TEXT("Manual edit creates an override"), Handler.HasRandomNumericRangeOverride(FirstHandle));
	TestTrue(TEXT("Same property on another asset shares the override"), Handler.HasRandomNumericRangeOverride(SecondHandle));
	CheckRange(SecondHandle, 12.0, 18.0);
	CheckRange(OtherProperty, 10.0, 20.0);
	Settings->RandomIntegerClampMin = 30;
	Settings->RandomIntegerClampMax = 40;
	CheckRange(FirstHandle, 12.0, 18.0);
	CheckRange(SecondHandle, 12.0, 18.0);

	if (Parameters == TEXT("ResetLiveDefaults"))
	{
		Handler.ToggleRandomRangeExpanded(FirstHandle);
		Handler.ResetRandomNumericRange(SecondHandle);
		TestFalse(TEXT("Reset removes the shared manual override"), Handler.HasRandomNumericRangeOverride(FirstHandle));
		CheckRange(FirstHandle, 30.0, 40.0);
		CheckRange(SecondHandle, 30.0, 40.0);
		TestTrue(TEXT("Reset preserves expansion state"), Handler.IsRandomRangeExpanded(FirstHandle));
		Settings->RandomIntegerClampMin = 50;
		Settings->RandomIntegerClampMax = 60;
		CheckRange(FirstHandle, 50.0, 60.0);
		Handler.ResetRandomNumericRange(FirstHandle);
		CheckRange(FirstHandle, 50.0, 60.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDetailsPropertyCommandTest, "DataAssetManager.Integration.Details.CommandsUndoRedo", DataAssetManagerFlags::Flags)

/** @brief Executes the same property commands used by Slate against real property handles. */
bool FDetailsPropertyCommandTest::RunTest(const FString& Parameters)
{
	using namespace DataAssetManagerTests;
	FScopedTestDataAsset Fixture(MakeUniqueAssetName(TEXT("DetailsCommands")));
	UTestDataAsset* Asset = Fixture.GetAssetAs<UTestDataAsset>();
	if (!Asset || !GEditor)
	{
		AddError(TEXT("Editor fixture unavailable"));
		return false;
	}
	Asset->SetFlags(RF_Transactional);
	const FLinearColor Before(-1, -1, -1, -1);
	Asset->Color = Before;
	Asset->Colors = { FLinearColor::Red, FLinearColor::Green, FLinearColor::Blue };
	FPropertyEditorModule& Module = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	TSharedRef<IPropertyRowGenerator> Generator = Module.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Asset });
	const TSharedPtr<IPropertyHandle> Color = FindHandle(Generator->GetRootTreeNodes(), TEXT("Color"));
	const TSharedPtr<IPropertyHandle> Colors = FindHandle(Generator->GetRootTreeNodes(), TEXT("Colors"));
	if (!Color || !Colors || !Colors->AsArray())
	{
		AddError(TEXT("Real property handles unavailable"));
		return false;
	}
	FDataAssetDetailsExtensionHandler Handler;
	Handler.RandomizeProperty(Color, {});
	const FLinearColor Applied = Asset->Color;
	TestNotEqual(TEXT("Randomization changes the color"), Applied, Before);
	if (!TestTrue(TEXT("Randomize undo succeeds"), GEditor->UndoTransaction()))
	{
		return false;
	}
	TestEqual(TEXT("Randomize undo restores value"), Asset->Color, Before);
	if (!TestTrue(TEXT("Randomize redo succeeds"), GEditor->RedoTransaction()))
	{
		return false;
	}
	TestEqual(TEXT("Randomize redo restores generated value"), Asset->Color, Applied);
	const TSharedPtr<IPropertyHandle> Middle = Colors->AsArray()->GetElement(1);
	FDataAssetDetailsExtensionHandler::MoveArrayElement(Middle, {}, -1);
	TestTrue(TEXT("Move preserves all elements in the expected order"), Asset->Colors == TArray<FLinearColor>{ FLinearColor::Green, FLinearColor::Red, FLinearColor::Blue });
	if (!TestTrue(TEXT("Move undo succeeds"), GEditor->UndoTransaction()))
	{
		return false;
	}
	TestTrue(TEXT("Move undo restores original order"), Asset->Colors == TArray<FLinearColor>{ FLinearColor::Red, FLinearColor::Green, FLinearColor::Blue });
	if (!TestTrue(TEXT("Move redo succeeds"), GEditor->RedoTransaction()))
	{
		return false;
	}
	TestTrue(TEXT("Move redo restores new order"), Asset->Colors == TArray<FLinearColor>{ FLinearColor::Green, FLinearColor::Red, FLinearColor::Blue });
	return true;
}
