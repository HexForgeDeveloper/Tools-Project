// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Customization/DataAssetDetailsExtensionHandler.h"
#include "Customization/DataAssetDetailsExtensionHelpers.h"
#include "DeveloperSettings/DataAssetManagerSettings.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "Engine/DataAsset.h"
#include "IPropertyUtilities.h"
#include "Logging/DataAssetManagerLog.h"
#include "Math/Color.h"
#include "PropertyHandle.h"
#include "Services/DataAssetRandomValueService.h"
#include "ScopedTransaction.h"
#include "String/LexFromString.h"
#include "Styling/AppStyle.h"
#include "Textures/SlateIcon.h"
#include "UObject/UnrealType.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "DataAssetDetailsExtensionHandler"

void FDataAssetDetailsExtensionHandler::MoveArrayElement(const TSharedPtr<IPropertyHandle>& PropertyHandle, TWeakPtr<IPropertyUtilities> WeakPropertyUtilities, int32 Offset)
{
	if (Offset != -1 && Offset != 1)
	{
		return;
	}
	DataAssetManager::DetailsExtensions::MoveElementToNeighbor(PropertyHandle, WeakPropertyUtilities, Offset);
}

FDataAssetDetailsExtensionHandler::FRandomNumericRange& FDataAssetDetailsExtensionHandler::GetOrCreateRandomNumericRange(const TSharedPtr<IPropertyHandle>& PropertyHandle)
{
	const FString Key = PropertyHandle.IsValid() ? DataAssetManager::DetailsExtensions::GetRandomRangeKey(*PropertyHandle) : FString();
	FRandomNumericRange& Range = RandomNumericRanges.FindOrAdd(Key);

	if (!Range.bUserOverride && PropertyHandle.IsValid())
	{
		if (const FNumericProperty* NumericProperty = DataAssetManager::DetailsExtensions::GetSupportedNumericProperty(PropertyHandle))
		{
			DataAssetManager::DetailsExtensions::GetDefaultRandomNumericRange(*PropertyHandle, *NumericProperty, Range.Min, Range.Max);
		}
	}

	return Range;
}

void FDataAssetDetailsExtensionHandler::SetRandomNumericRangeMin(const TSharedPtr<IPropertyHandle>& PropertyHandle, double Value)
{
	if (!PropertyHandle.IsValid() || !FMath::IsFinite(Value))
	{
		return;
	}

	FRandomNumericRange& Range = GetOrCreateRandomNumericRange(PropertyHandle);
	Range.bUserOverride = true;
	Range.Min = Value;
	if (Range.Min > Range.Max)
	{
		Range.Max = Range.Min;
	}
}

void FDataAssetDetailsExtensionHandler::SetRandomNumericRangeMax(const TSharedPtr<IPropertyHandle>& PropertyHandle, double Value)
{
	if (!PropertyHandle.IsValid() || !FMath::IsFinite(Value))
	{
		return;
	}

	FRandomNumericRange& Range = GetOrCreateRandomNumericRange(PropertyHandle);
	Range.bUserOverride = true;
	Range.Max = Value;
	if (Range.Max < Range.Min)
	{
		Range.Min = Range.Max;
	}
}

bool FDataAssetDetailsExtensionHandler::IsRandomRangeExpanded(const TSharedPtr<IPropertyHandle>& PropertyHandle) const
{
	if (!PropertyHandle.IsValid())
	{
		return false;
	}

	const FString Key = DataAssetManager::DetailsExtensions::GetRandomRangeExpansionKey(*PropertyHandle);
	return !Key.IsEmpty() && ExpandedRandomRangeKeys.Contains(Key);
}

void FDataAssetDetailsExtensionHandler::ToggleRandomRangeExpanded(const TSharedPtr<IPropertyHandle>& PropertyHandle)
{
	if (!PropertyHandle.IsValid())
	{
		return;
	}

	const FString Key = DataAssetManager::DetailsExtensions::GetRandomRangeExpansionKey(*PropertyHandle);
	if (Key.IsEmpty())
	{
		return;
	}

	if (ExpandedRandomRangeKeys.Contains(Key))
	{
		ExpandedRandomRangeKeys.Remove(Key);
	}
	else
	{
		ExpandedRandomRangeKeys.Add(Key);
	}
}

TSharedRef<SWidget> FDataAssetDetailsExtensionHandler::MakeRandomRangeToggleButton(const TSharedPtr<IPropertyHandle>& PropertyHandle)
{
	/* clang-format off */
	return SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.ContentPadding(FMargin(1.0f))
		.ToolTipText(LOCTEXT("ToggleRandomRangeTooltip", "Show random range"))
		.OnClicked_Lambda([this, PropertyHandle]()
			{
				ToggleRandomRangeExpanded(PropertyHandle);
				return FReply::Handled();
			})
			[
				SNew(SBox)
				.WidthOverride(14.0f)
				.HeightOverride(14.0f)
				[
					SNew(SImage)
					.Image_Lambda([this, PropertyHandle]()
						{
							return IsRandomRangeExpanded(PropertyHandle)
								? FAppStyle::Get().GetBrush("TreeArrow_Expanded")
								: FAppStyle::Get().GetBrush("TreeArrow_Collapsed");
						})
				]
			];
	/* clang-format on */
}

TSharedRef<SWidget> FDataAssetDetailsExtensionHandler::MakeRandomRangeControls(const TSharedPtr<IPropertyHandle>& PropertyHandle)
{
	const FNumericProperty* NumericProperty = DataAssetManager::DetailsExtensions::GetSupportedNumericProperty(PropertyHandle);
	const bool bIntegerProperty = NumericProperty && NumericProperty->IsInteger();
	const TOptional<int32> MinFractionalDigits = bIntegerProperty ? TOptional<int32>(0) : TOptional<int32>(1);
	const TOptional<int32> MaxFractionalDigits = bIntegerProperty ? TOptional<int32>(0) : TOptional<int32>(3);
	const double Delta = bIntegerProperty ? 1.0 : 0.1;

	/* clang-format off */
	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SBox)
				.WidthOverride(30.0f)
				[
					SNumericEntryBox<double>::BuildLabel(LOCTEXT("RandomRangeMinLabel", "Min"), FLinearColor::White, SNumericEntryBox<double>::RedLabelBackgroundColor)
				]
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SBox)
				.WidthOverride(64.0f)
				[
					SNew(SNumericEntryBox<double>)
					.AllowSpin(true)
					.Delta(Delta)
					.MinDesiredValueWidth(54.0f)
					.MinFractionalDigits(MinFractionalDigits)
					.MaxFractionalDigits(MaxFractionalDigits)
					.Value_Lambda([this, PropertyHandle]()
						{
							return TOptional<double>(GetOrCreateRandomNumericRange(PropertyHandle).Min);
						})
					.OnValueChanged_Lambda([this, PropertyHandle](double Value)
						{
							SetRandomNumericRangeMin(PropertyHandle, Value);
						})
					.OnValueCommitted_Lambda([this, PropertyHandle](double Value, ETextCommit::Type)
						{
							SetRandomNumericRangeMin(PropertyHandle, Value);
						})
				]
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(2.0f, 0.0f, 0.0f, 0.0f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SBox)
				.WidthOverride(30.0f)
				[
					SNumericEntryBox<double>::BuildLabel(
					LOCTEXT("RandomRangeMaxLabel", "Max"),
					FLinearColor::White,
					SNumericEntryBox<double>::GreenLabelBackgroundColor)
				]
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SBox)
				.WidthOverride(64.0f)
				[
					SNew(SNumericEntryBox<double>)
					.AllowSpin(true)
					.Delta(Delta)
					.MinDesiredValueWidth(54.0f)
					.MinFractionalDigits(MinFractionalDigits)
					.MaxFractionalDigits(MaxFractionalDigits)
					.Value_Lambda([this, PropertyHandle]()
						{
							return TOptional<double>(GetOrCreateRandomNumericRange(PropertyHandle).Max);
						})
					.OnValueChanged_Lambda([this, PropertyHandle](double Value)
						{
							SetRandomNumericRangeMax(PropertyHandle, Value);
						})
					.OnValueCommitted_Lambda([this, PropertyHandle](double Value, ETextCommit::Type)
						{
							SetRandomNumericRangeMax(PropertyHandle, Value);
						})
				]
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			MakeRandomRangeResetButton(PropertyHandle)
		];
	/* clang-format on */
}

TSharedRef<SWidget> FDataAssetDetailsExtensionHandler::MakeRandomizeButton(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities>& WeakPropertyUtilities)
{
	/* clang-format off */
	return SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.ContentPadding(FMargin(1.0f))
		.ToolTipText(LOCTEXT("RandomizePropertyTooltip", "Randomize value"))
		.IsEnabled_Lambda([PropertyHandle]()
			{
				return DataAssetManager::DetailsExtensions::CanRandomizeProperty(PropertyHandle);
			})
		.OnClicked_Lambda([this, PropertyHandle, WeakPropertyUtilities]()
			{
				RandomizeProperty(PropertyHandle, WeakPropertyUtilities);
				return FReply::Handled();
			})
			[
				SNew(SBox)
				.WidthOverride(16.0f)
				.HeightOverride(16.0f)
				[
					SNew(SImage)
					.Image(FSlateIcon(FName("StateTreeEditorStyle"), "StateTreeEditor.TrySelectChildrenAtRandom").GetIcon())
				]
			];
	/* clang-format on */
}

void FDataAssetDetailsExtensionHandler::RandomizeProperty(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities> WeakPropertyUtilities)
{
	if (!DataAssetManager::DetailsExtensions::CanRandomizeProperty(PropertyHandle))
	{
		return;
	}

	FString RandomValueText;
	if (const FNumericProperty* NumericProperty = DataAssetManager::DetailsExtensions::GetSupportedNumericProperty(PropertyHandle))
	{
		const FRandomNumericRange& Range = GetOrCreateRandomNumericRange(PropertyHandle);
		RandomValueText = NumericProperty->IsInteger()
			? FDataAssetRandomValueService::GenerateInteger(*NumericProperty, Range.Min, Range.Max)
			: DataAssetManager::DetailsExtensions::GenerateRandomFloatingPointValueText(Range.Min, Range.Max);
	}
	else if (const FStructProperty* StructProperty = DataAssetManager::DetailsExtensions::GetSupportedColorStructProperty(PropertyHandle))
	{
		RandomValueText = DataAssetManager::DetailsExtensions::GenerateRandomColorValueText(*StructProperty);
	}

	if (RandomValueText.IsEmpty())
	{
		UE_LOG(SDataAssetManagerLog, Warning, TEXT("Failed to generate random property value"));
		return;
	}

	FScopedTransaction Transaction(LOCTEXT("RandomizePropertyTransaction", "Randomize Property"));
	const FPropertyAccess::Result SetResult = PropertyHandle->SetValueFromFormattedString(RandomValueText);
	if (SetResult != FPropertyAccess::Success)
	{
		Transaction.Cancel();
		UE_LOG(SDataAssetManagerLog, Warning, TEXT("Failed to set random property value '%s'"), *RandomValueText);
		return;
	}

	if (const TSharedPtr<IPropertyUtilities> PropertyUtilities = WeakPropertyUtilities.Pin())
	{
		const FPropertyChangedEvent ChangeEvent(PropertyHandle->GetProperty(), EPropertyChangeType::ValueSet);
		PropertyUtilities->NotifyFinishedChangingProperties(ChangeEvent);
		PropertyUtilities->RequestForceRefresh();
	}
	else
	{
		PropertyHandle->NotifyFinishedChangingProperties();
		PropertyHandle->RequestRebuildChildren();
	}
}

bool FDataAssetDetailsExtensionHandler::IsPropertyExtendable(const UClass* InObjectClass, const IPropertyHandle& PropertyHandle) const
{
	if (!InObjectClass || !InObjectClass->IsChildOf(UDataAsset::StaticClass()))
	{
		return false;
	}

	return DataAssetManager::DetailsExtensions::IsArrayElementMoveExtendable(PropertyHandle) || DataAssetManager::DetailsExtensions::IsPropertyRandomizable(PropertyHandle);
}

void FDataAssetDetailsExtensionHandler::ExtendWidgetRow(FDetailWidgetRow& InWidgetRow, const IDetailLayoutBuilder& InDetailBuilder, const UClass* InObjectClass, TSharedPtr<IPropertyHandle> PropertyHandle)
{
	if (!PropertyHandle.IsValid())
	{
		return;
	}

	static_cast<void>(InObjectClass);

	const bool bShowMoveControls = DataAssetManager::DetailsExtensions::IsArrayElementMoveExtendable(*PropertyHandle);
	const bool bShowRandomRangeControls = DataAssetManager::DetailsExtensions::GetSupportedNumericProperty(*PropertyHandle) != nullptr;
	const bool bShowRandomizeButton = DataAssetManager::DetailsExtensions::IsPropertyRandomizable(*PropertyHandle);
	if (!bShowMoveControls && !bShowRandomizeButton)
	{
		return;
	}

	const TWeakPtr<IPropertyUtilities> WeakPropertyUtilities = InDetailBuilder.GetPropertyUtilities();
	const TSharedRef<SWidget> ExistingValueWidget = InWidgetRow.ValueWidget.Widget;
	const EHorizontalAlignment ExistingValueHorizontalAlignment = InWidgetRow.ValueWidget.HorizontalAlignment;
	const EVerticalAlignment ExistingValueVerticalAlignment = InWidgetRow.ValueWidget.VerticalAlignment;
	const TOptional<float> ExistingMinWidth = InWidgetRow.ValueWidget.MinWidth;
	const TOptional<float> ExistingMaxWidth = InWidgetRow.ValueWidget.MaxWidth;

	float ExtraWidth = 0.0f;
	if (bShowMoveControls)
	{
		ExtraWidth += DataAssetManager::DetailsExtensions::ArrayMoveControlsWidth;
	}
	if (bShowRandomizeButton)
	{
		if (bShowRandomRangeControls)
		{
			ExtraWidth += DataAssetManager::DetailsExtensions::RandomRangeToggleControlWidth;
			ExtraWidth += DataAssetManager::DetailsExtensions::RandomRangeControlsWidth;
			ExtraWidth += DataAssetManager::DetailsExtensions::RandomRangeResetControlWidth;
		}
		ExtraWidth += DataAssetManager::DetailsExtensions::RandomNumericControlWidth;
	}

	TOptional<float> ExtendedMinWidth = ExistingMinWidth;
	TOptional<float> ExtendedMaxWidth = ExistingMaxWidth;
	if (ExtendedMinWidth.IsSet())
	{
		ExtendedMinWidth = ExtendedMinWidth.GetValue() + ExtraWidth;
	}
	if (ExtendedMaxWidth.IsSet())
	{
		ExtendedMaxWidth = ExtendedMaxWidth.GetValue() + ExtraWidth;
	}

	const TSharedRef<SHorizontalBox> ValueContent = SNew(SHorizontalBox);

	/** @brief Use a uniform numeric editor width to align extension controls across property rows. */
	const TSharedRef<SWidget> SizedValueWidget = bShowRandomRangeControls
		? StaticCastSharedRef<SWidget>(
			SNew(SBox)
			.WidthOverride(DataAssetManager::DetailsExtensions::NumericEditorWidth)
			[
				ExistingValueWidget
			])
			: ExistingValueWidget;

	/* clang-format off */
	ValueContent->AddSlot()
	.AutoWidth()
	.VAlign(VAlign_Center)
	[
		SizedValueWidget
	];

	if (bShowMoveControls)
	{
		ValueContent->AddSlot()
			.AutoWidth()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			.Padding(4.0f, 1.0f, 0.0f, 1.0f)
			[
				DataAssetManager::DetailsExtensions::MakeMoveControls(PropertyHandle, WeakPropertyUtilities)
			];
	}

	if (bShowRandomizeButton)
	{
		if (bShowRandomRangeControls)
		{
			ValueContent->AddSlot()
			.AutoWidth()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			.Padding(4.0f, 1.0f, 0.0f, 1.0f)
			[
				MakeRandomRangeToggleButton(PropertyHandle)
			];

			ValueContent->AddSlot()
			.AutoWidth()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			.Padding(2.0f, 1.0f, 0.0f, 1.0f)
			[
				SNew(SBox)
				.Visibility_Lambda([this, PropertyHandle]()
					{
						return IsRandomRangeExpanded(PropertyHandle) ? EVisibility::Visible : EVisibility::Collapsed;
					})
					[
						MakeRandomRangeControls(PropertyHandle)
					]
			];
		}

		ValueContent->AddSlot()
		.AutoWidth()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.Padding(4.0f, 1.0f, 0.0f, 1.0f)
		[
			MakeRandomizeButton(PropertyHandle, WeakPropertyUtilities)
		];
	}

	InWidgetRow.ValueContent()
		.HAlign(ExistingValueHorizontalAlignment)
		.VAlign(ExistingValueVerticalAlignment)
		.MinDesiredWidth(ExtendedMinWidth)
		.MaxDesiredWidth(ExtendedMaxWidth)
		[
			ValueContent
		];
	/* clang-format on */
}

bool FDataAssetDetailsExtensionHandler::HasRandomNumericRangeOverride(const TSharedPtr<IPropertyHandle>& PropertyHandle) const
{
	if (!PropertyHandle.IsValid())
	{
		return false;
	}

	const FRandomNumericRange* Range = RandomNumericRanges.Find(DataAssetManager::DetailsExtensions::GetRandomRangeKey(*PropertyHandle));
	return Range && Range->bUserOverride;
}

void FDataAssetDetailsExtensionHandler::ResetRandomNumericRange(const TSharedPtr<IPropertyHandle>& PropertyHandle)
{
	if (PropertyHandle.IsValid())
	{
		RandomNumericRanges.Remove(DataAssetManager::DetailsExtensions::GetRandomRangeKey(*PropertyHandle));
	}
}

TSharedRef<SWidget> FDataAssetDetailsExtensionHandler::MakeRandomRangeResetButton(const TSharedPtr<IPropertyHandle>& PropertyHandle)
{
	/* clang-format off */
	return SNew(SBox)
	.WidthOverride(DataAssetManager::DetailsExtensions::RandomRangeResetControlWidth)
	[
		SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.ContentPadding(FMargin(1.0f))
		.ToolTipText(LOCTEXT("ResetRandomRangeTooltip", "Reset the random range to current Project Settings and property clamp metadata"))
		.IsEnabled_Lambda([this, PropertyHandle]()
		{
			return HasRandomNumericRangeOverride(PropertyHandle);
		})
		.OnClicked_Lambda([this, PropertyHandle]()
		{
			ResetRandomNumericRange(PropertyHandle);
			return FReply::Handled();
		})
		[
			SNew(SImage)
			.Image(FAppStyle::GetBrush("PropertyWindow.DiffersFromDefault"))
		]
	];
	/* clang-format on */
}

#undef LOCTEXT_NAMESPACE
