// Copyright (c) 2026 DimAlek. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PropertyHandle.h"

class FNumericProperty;
class FStructProperty;
class IPropertyUtilities;
class SWidget;

/** @brief Property inspection, randomization and array editing helpers for Details extensions. */
namespace DataAssetManager::DetailsExtensions
{
	/** @brief Provides GetArrayElementIndex for Details extension controls. */
	int32 GetArrayElementIndex(const IPropertyHandle& PropertyHandle);

	/** @brief Provides GetArrayElementIndex for Details extension controls. */
	int32 GetArrayElementIndex(const TSharedPtr<IPropertyHandle>& PropertyHandle);

	/** @brief Provides IsArrayElementMoveExtendable for Details extension controls. */
	bool IsArrayElementMoveExtendable(const IPropertyHandle& PropertyHandle);

	/** @brief Provides GetSupportedNumericProperty for Details extension controls. */
	const FNumericProperty* GetSupportedNumericProperty(const IPropertyHandle& PropertyHandle);

	/** @brief Provides GetSupportedNumericProperty for Details extension controls. */
	const FNumericProperty* GetSupportedNumericProperty(const TSharedPtr<IPropertyHandle>& PropertyHandle);

	/** @brief Provides GetSupportedColorStructProperty for Details extension controls. */
	const FStructProperty* GetSupportedColorStructProperty(const IPropertyHandle& PropertyHandle);

	/** @brief Provides GetSupportedColorStructProperty for Details extension controls. */
	const FStructProperty* GetSupportedColorStructProperty(const TSharedPtr<IPropertyHandle>& PropertyHandle);

	/** @brief Provides IsPropertyRandomizable for Details extension controls. */
	bool IsPropertyRandomizable(const IPropertyHandle& PropertyHandle);

	/** @brief Provides CanRandomizeProperty for Details extension controls. */
	bool CanRandomizeProperty(const TSharedPtr<IPropertyHandle>& PropertyHandle);

	/** @brief Provides GetArrayMoveData for Details extension controls. */
	bool GetArrayMoveData(const TSharedPtr<IPropertyHandle>& PropertyHandle, int32 Offset, TSharedPtr<IPropertyHandle>& OutParentHandle, TSharedPtr<IPropertyHandleArray>& OutArrayHandle, int32& OutCurrentIndex, int32& OutTargetIndex);

	/** @brief Provides CanMoveElement for Details extension controls. */
	bool CanMoveElement(const TSharedPtr<IPropertyHandle>& PropertyHandle, int32 Offset);

	/** @brief Provides MakeMoveButton for Details extension controls. */
	TSharedRef<SWidget> MakeMoveButton(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities>& WeakPropertyUtilities, int32 Offset, const FName IconName, const FText& ToolTipText);

	/** @brief Provides TryGetIntegerMetaData for Details extension controls. */
	bool TryGetIntegerMetaData(const IPropertyHandle& PropertyHandle, const FName& MetaDataName, int64& OutValue);

	/** @brief Provides TryGetFloatingPointMetaData for Details extension controls. */
	bool TryGetFloatingPointMetaData(const IPropertyHandle& PropertyHandle, const FName& MetaDataName, double& OutValue);

	/** @brief Returns a property key shared across asset instances, including declaring type and nested path. */
	FString GetRandomRangeKey(const IPropertyHandle& PropertyHandle);

	/** @brief Returns an expansion key for the property and the exact selected object set. */
	FString GetRandomRangeExpansionKey(const IPropertyHandle& PropertyHandle);

	/** @brief Provides GetDefaultRandomNumericRange for Details extension controls. */
	void GetDefaultRandomNumericRange(const IPropertyHandle& PropertyHandle, const FNumericProperty& NumericProperty, double& OutMinValue, double& OutMaxValue);

	/** @brief Provides GenerateRandomFloatingPointValueText for Details extension controls. */
	FString GenerateRandomFloatingPointValueText(double MinValue, double MaxValue);

	/** @brief Provides GenerateRandomColorValueText for Details extension controls. */
	FString GenerateRandomColorValueText(const FStructProperty& StructProperty);

	/** @brief Provides MakeMoveControls for Details extension controls. */
	TSharedRef<SWidget> MakeMoveControls(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities>& WeakPropertyUtilities);

	/** @brief Provides MoveElementToNeighbor for Details extension controls. */
	void MoveElementToNeighbor(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities> WeakPropertyUtilities, int32 Offset);

	/** @brief Extension control width in Slate units. */
	inline constexpr float ArrayMoveControlsWidth = 44.0f;

	/** @brief Uniform numeric editor width in Slate units, aligning extension controls across numeric rows. */
	inline constexpr float NumericEditorWidth = 100.0f;

	/** @brief Extension control width in Slate units. */
	inline constexpr float RandomRangeControlsWidth = 204.0f;

	/** @brief Width reserved for the random-range reset button in Slate units. */
	inline constexpr float RandomRangeResetControlWidth = 24.0f;

	/** @brief Extension control width in Slate units. */
	inline constexpr float RandomRangeToggleControlWidth = 24.0f;

	/** @brief Extension control width in Slate units. */
	inline constexpr float RandomNumericControlWidth = 24.0f;
} // namespace DataAssetManager::DetailsExtensions
