// Copyright (c) 2026 DimAlek. All Rights Reserved.
#include "ContentBrowserThresholdDataSource.h"
#include "ContentBrowserItem.h"
#include "Filters/ContentBrowserToolkitFilterExtension.h"
#include "Misc/AutomationTest.h"
#include "Settings/ContentBrowserToolkitSettings.h"
#include "UObject/StrongObjectPtr.h"

bool UContentBrowserThresholdDataSource::GetItemAttribute(const FContentBrowserItemData& Item, bool bIncludeMetaData,
	FName Key, FContentBrowserItemDataAttributeValue& Value)
{
	if (Key == ContentBrowserItemAttributes::ItemDiskSize && DiskSize.IsSet())
	{
		Value.SetValue(DiskSize.GetValue());
		return true;
	}
	return false;
}

bool UContentBrowserThresholdDataSource::Legacy_TryGetAssetData(const FContentBrowserItemData& Item, FAssetData& OutAsset)
{
	OutAsset = Asset;
	return Asset.IsValid();
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_COMPLEX_AUTOMATION_TEST(FContentBrowserThresholdTest, "ContentBrowserToolkit.Filters.Thresholds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/** @brief Registers cases using stable production filter IDs so renamed IDs fail discovery. */
void FContentBrowserThresholdTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (const TCHAR* Id : { TEXT("CBTK_LargeAssets"), TEXT("CBTK_TinyAssets"), TEXT("CBTK_LargeTextures") })
	{
		Names.Add(Id);
		Commands.Add(Id);
	}
}

/** @brief Exercises registered predicates at configured boundaries, including unknown and zero sizes.
 * @note Settings are restored on exit; the fixture neither loads nor saves assets.
 */
bool FContentBrowserThresholdTest::RunTest(const FString& Parameters)
{
	auto* Settings = UContentBrowserToolkitSettings::GetMutable();
	const TGuardValue<int32> LargeSetting(Settings->LargeAssetThresholdMB, 2);
	const TGuardValue<int32> TinySetting(Settings->TinyAssetThresholdKB, 8);
	const TGuardValue<int32> TextureSetting(Settings->LargeTextureMaxSize, 256);
	TArray<TSharedRef<FFrontendFilter>> Filters;
	GetDefault<UContentBrowserToolkitFilterExtension>()->AddFrontEndFilterExtensions(nullptr, Filters);
	const auto* Found = Filters.FindByPredicate([&Parameters](const TSharedRef<FFrontendFilter>& Filter) {
		return Filter->GetName() == Parameters;
	});
	if (!Found)
	{
		AddError(TEXT("Stable threshold filter ID is missing."));
		return false;
	}
	const auto& Filter = *Found;
	const bool bTiny = Parameters == TEXT("CBTK_TinyAssets");
	const bool bTexture = Parameters == TEXT("CBTK_LargeTextures");
	const int64 Threshold = bTexture ? 256 : bTiny ? 8 * 1024
												   : 2 * 1024 * 1024;
	TestTrue(TEXT("Name includes the inclusive comparison"), Filter->GetDisplayName().ToString().Contains(bTiny ? TEXT("<=") : TEXT(">=")));
	TestTrue(TEXT("Tooltip explicitly documents equality"), Filter->GetToolTipText().ToString().Contains(TEXT("including equality")));
	TStrongObjectPtr<UContentBrowserThresholdDataSource> Source(NewObject<UContentBrowserThresholdDataSource>());
	const FContentBrowserItem Item(FContentBrowserItemData(Source.Get(), EContentBrowserItemFlags::Type_File | EContentBrowserItemFlags::Category_Asset,
		TEXT("/All/Game/ThresholdFixture"), TEXT("ThresholdFixture"), FText::GetEmpty(), nullptr, TEXT("/Game/ThresholdFixture")));
	auto SetMetadata = [&Source](TOptional<int64> Value, bool bIsTexture = true) {
		Source->DiskSize = Value;
		FAssetDataTagMap Tags;
		if (Value.IsSet())
		{
			Tags.Add(TEXT("MaxTextureSize"), LexToString(Value.GetValue()));
		}
		Source->Asset = FAssetData(TEXT("/Game/ThresholdFixture"), TEXT("/Game"), TEXT("ThresholdFixture"),
			FTopLevelAssetPath(TEXT("/Script/Engine"), bIsTexture ? TEXT("Texture2D") : TEXT("Material")), MoveTemp(Tags));
	};
	for (int64 Offset : { -1ll, 0ll, 1ll })
	{
		SetMetadata(Threshold + Offset);
		const bool bExpected = Offset == 0 || (bTiny ? Offset < 0 : Offset > 0);
		TestEqual(FString::Printf(TEXT("Boundary offset %lld"), Offset), Filter->PassesFilter(Item), bExpected);
	}
	SetMetadata(TOptional<int64>());
	TestFalse(TEXT("Unknown metadata is excluded"), Filter->PassesFilter(Item));
	SetMetadata(0);
	TestFalse(TEXT("Zero is excluded for positive configured thresholds"), Filter->PassesFilter(Item));
	if (bTexture)
	{
		SetMetadata(Threshold, false);
		TestFalse(TEXT("A non-texture with a matching tag is excluded"), Filter->PassesFilter(Item));
	}
	return true;
}
#endif
