// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Customization/DataAssetDetailsExtensionHelpers.h"

#include "Customization/DataAssetDetailsExtensionHandler.h"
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

namespace DataAssetManager::DetailsExtensions
{
	/** @brief Largest integer for which double precision represents every integer up to this magnitude (2^53 - 1). */
	constexpr double MaxExactIntegerMagnitude = 9007199254740991.0;

	const FName ClampMinMetaDataName(TEXT("ClampMin"));
	const FName ClampMaxMetaDataName(TEXT("ClampMax"));

	int32 GetArrayElementIndex(const IPropertyHandle& PropertyHandle)
	{
		const int32 IndexInArray = PropertyHandle.GetIndexInArray();
		return IndexInArray != INDEX_NONE ? IndexInArray : PropertyHandle.GetArrayIndex();
	}

	int32 GetArrayElementIndex(const TSharedPtr<IPropertyHandle>& PropertyHandle)
	{
		if (!PropertyHandle.IsValid())
		{
			return INDEX_NONE;
		}

		return GetArrayElementIndex(*PropertyHandle);
	}

	bool IsArrayElementMoveExtendable(const IPropertyHandle& PropertyHandle)
	{
		const TSharedPtr<IPropertyHandle> ParentHandle = PropertyHandle.GetParentHandle();
		const TSharedPtr<IPropertyHandleArray> ArrayHandle = ParentHandle.IsValid() ? ParentHandle->AsArray() : nullptr;
		return GetArrayElementIndex(PropertyHandle) != INDEX_NONE && ArrayHandle.IsValid();
	}

	const FNumericProperty* GetSupportedNumericProperty(const IPropertyHandle& PropertyHandle)
	{
		const FNumericProperty* NumericProperty = CastField<const FNumericProperty>(PropertyHandle.GetProperty());
		if (!NumericProperty || NumericProperty->IsEnum())
		{
			return nullptr;
		}

		return NumericProperty->IsInteger() || NumericProperty->IsFloatingPoint()
			? NumericProperty
			: nullptr;
	}

	const FNumericProperty* GetSupportedNumericProperty(const TSharedPtr<IPropertyHandle>& PropertyHandle)
	{
		return PropertyHandle.IsValid()
			? GetSupportedNumericProperty(*PropertyHandle)
			: nullptr;
	}

	const FStructProperty* GetSupportedColorStructProperty(const IPropertyHandle& PropertyHandle)
	{
		const FStructProperty* StructProperty = CastField<const FStructProperty>(PropertyHandle.GetProperty());
		if (!StructProperty)
		{
			return nullptr;
		}

		return StructProperty->Struct == TBaseStructure<FColor>::Get() || StructProperty->Struct == TBaseStructure<FLinearColor>::Get()
			? StructProperty
			: nullptr;
	}

	const FStructProperty* GetSupportedColorStructProperty(const TSharedPtr<IPropertyHandle>& PropertyHandle)
	{
		return PropertyHandle.IsValid()
			? GetSupportedColorStructProperty(*PropertyHandle)
			: nullptr;
	}

	bool IsPropertyRandomizable(const IPropertyHandle& PropertyHandle)
	{
		return GetSupportedNumericProperty(PropertyHandle) != nullptr
			|| GetSupportedColorStructProperty(PropertyHandle) != nullptr;
	}

	bool CanRandomizeProperty(const TSharedPtr<IPropertyHandle>& PropertyHandle)
	{
		return PropertyHandle.IsValid()
			&& PropertyHandle->IsEditable()
			&& (GetSupportedNumericProperty(PropertyHandle) != nullptr || GetSupportedColorStructProperty(PropertyHandle) != nullptr);
	}

	bool GetArrayMoveData(const TSharedPtr<IPropertyHandle>& PropertyHandle, int32 Offset, TSharedPtr<IPropertyHandle>& OutParentHandle, TSharedPtr<IPropertyHandleArray>& OutArrayHandle, int32& OutCurrentIndex, int32& OutTargetIndex)
	{
		OutParentHandle = PropertyHandle.IsValid() ? PropertyHandle->GetParentHandle() : nullptr;
		OutArrayHandle = OutParentHandle.IsValid() ? OutParentHandle->AsArray() : nullptr;
		if (!PropertyHandle.IsValid() || !OutParentHandle.IsValid() || !OutArrayHandle.IsValid())
		{
			return false;
		}

		OutCurrentIndex = GetArrayElementIndex(PropertyHandle);
		if (OutCurrentIndex == INDEX_NONE)
		{
			return false;
		}

		uint32 NumElements = 0;
		if (OutArrayHandle->GetNumElements(NumElements) != FPropertyAccess::Success)
		{
			return false;
		}

		OutTargetIndex = OutCurrentIndex + Offset;
		return OutTargetIndex >= 0 && OutTargetIndex < static_cast<int32>(NumElements);
	}

	bool CanMoveElement(const TSharedPtr<IPropertyHandle>& PropertyHandle, int32 Offset)
	{
		TSharedPtr<IPropertyHandle> ParentHandle;
		TSharedPtr<IPropertyHandleArray> ArrayHandle;
		int32 CurrentIndex = INDEX_NONE;
		int32 TargetIndex = INDEX_NONE;
		return GetArrayMoveData(PropertyHandle, Offset, ParentHandle, ArrayHandle, CurrentIndex, TargetIndex);
	}

	void MoveElementToNeighbor(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities> WeakPropertyUtilities, int32 Offset);

	TSharedRef<SWidget> MakeMoveButton(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities>& WeakPropertyUtilities, int32 Offset, const FName IconName, const FText& ToolTipText)
	{
		/* clang-format off */
		return SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.ContentPadding(FMargin(1.0f))
			.ToolTipText(ToolTipText)
			.IsEnabled_Lambda([PropertyHandle, Offset]()
				{
					return CanMoveElement(PropertyHandle, Offset);
				})
			.OnClicked_Lambda([PropertyHandle, WeakPropertyUtilities, Offset]()
				{
					FDataAssetDetailsExtensionHandler::MoveArrayElement(PropertyHandle, WeakPropertyUtilities, Offset);
					return FReply::Handled();
				})
				[
					SNew(SImage)
					.Image(FAppStyle::GetBrush(IconName))
				];
		/* clang-format on */
	}

	bool TryGetIntegerMetaData(const IPropertyHandle& PropertyHandle, const FName& MetaDataName, int64& OutValue)
	{
		if (!PropertyHandle.HasMetaData(MetaDataName))
		{
			return false;
		}

		const FString& MetaDataValue = PropertyHandle.GetMetaData(MetaDataName);
		if (LexTryParseString(OutValue, *MetaDataValue))
		{
			return true;
		}

		double FloatingPointValue = 0.0;
		if (LexTryParseString(FloatingPointValue, *MetaDataValue)
			&& FMath::IsFinite(FloatingPointValue)
			&& FloatingPointValue >= -MaxExactIntegerMagnitude && FloatingPointValue <= MaxExactIntegerMagnitude)
		{
			OutValue = static_cast<int64>(FloatingPointValue);
			return true;
		}

		return false;
	}

	bool TryGetFloatingPointMetaData(const IPropertyHandle& PropertyHandle, const FName& MetaDataName, double& OutValue)
	{
		if (!PropertyHandle.HasMetaData(MetaDataName))
		{
			return false;
		}

		return LexTryParseString(OutValue, *PropertyHandle.GetMetaData(MetaDataName));
	}

	FString GetRandomRangeKey(const IPropertyHandle& PropertyHandle)
	{
		const FProperty* Property = PropertyHandle.GetProperty();
		return Property ? Property->GetPathName() + TEXT("|") + PropertyHandle.GeneratePathToProperty() : FString();
	}

	FString GetRandomRangeExpansionKey(const IPropertyHandle& PropertyHandle)
	{
		const FString PropertyKey = GetRandomRangeKey(PropertyHandle);
		if (PropertyKey.IsEmpty())
		{
			return FString();
		}
		TArray<UObject*> Objects;
		PropertyHandle.GetOuterObjects(Objects);
		TArray<FString> ObjectPaths;
		for (const UObject* Object : Objects)
		{
			if (IsValid(Object))
			{
				ObjectPaths.AddUnique(Object->GetPathName());
			}
		}
		if (ObjectPaths.IsEmpty())
		{
			return FString();
		}
		// Selection order must not affect expansion state.
		ObjectPaths.Sort();
		return PropertyKey + TEXT("|") + FString::Join(ObjectPaths, TEXT("|"));
	}

	void GetDefaultRandomNumericRange(const IPropertyHandle& PropertyHandle, const FNumericProperty& NumericProperty, double& OutMinValue, double& OutMaxValue)
	{
		if (NumericProperty.IsInteger())
		{
			const UDataAssetManagerSettings* Settings = GetDefault<UDataAssetManagerSettings>();
			int64 MinValue = Settings ? Settings->RandomIntegerClampMin : 0;
			int64 MaxValue = Settings ? Settings->RandomIntegerClampMax : 100;
			TryGetIntegerMetaData(PropertyHandle, ClampMinMetaDataName, MinValue);
			TryGetIntegerMetaData(PropertyHandle, ClampMaxMetaDataName, MaxValue);

			if (!NumericProperty.CanHoldValue(static_cast<int64>(-1)))
			{
				MinValue = FMath::Max<int64>(MinValue, 0);
				MaxValue = FMath::Max<int64>(MaxValue, 0);
			}

			if (MinValue > MaxValue)
			{
				MaxValue = MinValue;
			}

			OutMinValue = FMath::Clamp(static_cast<double>(MinValue), -MaxExactIntegerMagnitude, MaxExactIntegerMagnitude);
			OutMaxValue = FMath::Clamp(static_cast<double>(MaxValue), -MaxExactIntegerMagnitude, MaxExactIntegerMagnitude);
			if (OutMinValue > OutMaxValue)
			{
				OutMaxValue = OutMinValue;
			}
			return;
		}

		const UDataAssetManagerSettings* Settings = GetDefault<UDataAssetManagerSettings>();
		double MinValue = Settings ? Settings->RandomFloatClampMin : 0.0;
		double MaxValue = Settings ? Settings->RandomFloatClampMax : 1.0;
		TryGetFloatingPointMetaData(PropertyHandle, ClampMinMetaDataName, MinValue);
		TryGetFloatingPointMetaData(PropertyHandle, ClampMaxMetaDataName, MaxValue);

		if (MinValue > MaxValue)
		{
			MaxValue = MinValue;
		}

		OutMinValue = MinValue;
		OutMaxValue = MaxValue;
	}

	FString GenerateRandomFloatingPointValueText(double MinValue, double MaxValue)
	{
		if (MinValue > MaxValue)
		{
			MaxValue = MinValue;
		}

		const double RandomValue = FMath::Lerp(MinValue, MaxValue, static_cast<double>(FMath::FRand()));
		return FString::SanitizeFloat(RandomValue);
	}

	FString GenerateRandomColorValueText(const FStructProperty& StructProperty)
	{
		if (StructProperty.Struct == TBaseStructure<FColor>::Get())
		{
			return FColor(
				FMath::RandRange(0, 255),
				FMath::RandRange(0, 255),
				FMath::RandRange(0, 255),
				255)
				.ToString();
		}

		if (StructProperty.Struct == TBaseStructure<FLinearColor>::Get())
		{
			return FLinearColor(FMath::FRand(), FMath::FRand(), FMath::FRand(), 1.0f).ToString();
		}

		return FString();
	}

	TSharedRef<SWidget> MakeMoveControls(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities>& WeakPropertyUtilities)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				MakeMoveButton(PropertyHandle,WeakPropertyUtilities, -1, TEXT("Icons.ArrowUp"), LOCTEXT("MoveArrayElementUpTooltip", "Move array element up"))
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				MakeMoveButton(PropertyHandle, WeakPropertyUtilities, 1, TEXT("Icons.ArrowDown"), LOCTEXT("MoveArrayElementDownTooltip", "Move array element down"))
			];
	}

	void MoveElementToNeighbor(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities> WeakPropertyUtilities, int32 Offset)
	{
		TSharedPtr<IPropertyHandle> ParentHandle;
		TSharedPtr<IPropertyHandleArray> ArrayHandle;
		int32 CurrentIndex = INDEX_NONE;
		int32 TargetIndex = INDEX_NONE;
		if (!GetArrayMoveData(PropertyHandle, Offset, ParentHandle, ArrayHandle, CurrentIndex, TargetIndex))
		{
			UE_LOG(SDataAssetManagerLog, Warning, TEXT("Failed to resolve array element move context"));
			return;
		}

		FScopedTransaction Transaction(LOCTEXT("MoveArrayElementTransaction", "Move Array Element"));

		ParentHandle->NotifyPreChange();
		const FPropertyAccess::Result MoveResult = ArrayHandle->MoveElementTo(CurrentIndex, TargetIndex);
		if (MoveResult != FPropertyAccess::Success)
		{
			Transaction.Cancel();
			UE_LOG(SDataAssetManagerLog, Warning, TEXT("Failed to move array element from %d to %d"), CurrentIndex, TargetIndex);
			return;
		}

		ParentHandle->NotifyPostChange(EPropertyChangeType::ArrayMove);
		const FPropertyChangedEvent MoveEvent(ParentHandle->GetProperty(), EPropertyChangeType::ArrayMove);

		if (const TSharedPtr<IPropertyUtilities> PropertyUtilities = WeakPropertyUtilities.Pin())
		{
			PropertyUtilities->NotifyFinishedChangingProperties(MoveEvent);
			PropertyUtilities->RequestForceRefresh();
		}
		else
		{
			ParentHandle->NotifyFinishedChangingProperties();
			ParentHandle->RequestRebuildChildren();
		}
	}

} // namespace DataAssetManager::DetailsExtensions
#undef LOCTEXT_NAMESPACE
