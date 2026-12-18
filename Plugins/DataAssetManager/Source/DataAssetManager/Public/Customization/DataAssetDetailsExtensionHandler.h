// Copyright (c) 2026 DimAlek. All Rights Reserved.

#pragma once

#include "Containers/Map.h"
#include "Containers/Set.h"
#include "IDetailPropertyExtensionHandler.h"

class IPropertyUtilities;
class SWidget;

/**
 * @brief Detail panel extension handler that adds custom controls for supported Data Asset property rows.
 */
class DATAASSETMANAGER_API FDataAssetDetailsExtensionHandler final : public IDetailPropertyExtensionHandler
{
public:
	/**
	 * @brief Checks whether the supplied property handle can receive custom detail row UI.
	 * @param InObjectClass Class that owns the property.
	 * @param PropertyHandle Property handle being inspected.
	 * @return true when the handler can extend the property row.
	 */
	virtual bool IsPropertyExtendable(const UClass* InObjectClass, const IPropertyHandle& PropertyHandle) const override;

	/**
	 * @brief Adds custom widgets to an extendable property row.
	 * @param InWidgetRow Detail row being extended.
	 * @param InDetailBuilder Detail layout builder that owns the row.
	 * @param InObjectClass Class that owns the property.
	 * @param PropertyHandle Property handle being extended.
	 */
	virtual void ExtendWidgetRow(FDetailWidgetRow& InWidgetRow, const IDetailLayoutBuilder& InDetailBuilder, const UClass* InObjectClass, TSharedPtr<IPropertyHandle> PropertyHandle) override;

	/** @brief Randomizes a supported property through its real editor handle and records an undo transaction. */
	void RandomizeProperty(const TSharedPtr<IPropertyHandle>& PropertyHandle, TWeakPtr<IPropertyUtilities> WeakPropertyUtilities);

	/** @brief Moves an array element by one position; invalid handles and boundary moves leave data unchanged. */
	static void MoveArrayElement(const TSharedPtr<IPropertyHandle>& PropertyHandle, TWeakPtr<IPropertyUtilities> WeakPropertyUtilities, int32 Offset);

private:
	struct FRandomNumericRange
	{
		double Min = 0.0;
		double Max = 0.0;
	};

	/** @brief Returns the cached range or initializes it using the property's default bounds when available. */
	FRandomNumericRange& GetOrCreateRandomNumericRange(const TSharedPtr<IPropertyHandle>& PropertyHandle);
	
	/** @brief Sets the lower bound and raises the upper bound if needed to keep the range ordered. */
	void SetRandomNumericRangeMin(const TSharedPtr<IPropertyHandle>& PropertyHandle, double Value);
	
	/** @brief Sets the upper bound and lowers the lower bound if needed to keep the range ordered. */
	void SetRandomNumericRangeMax(const TSharedPtr<IPropertyHandle>& PropertyHandle, double Value);
	
	/** @brief Returns whether the range controls are expanded for the given property. */
	bool IsRandomRangeExpanded(const TSharedPtr<IPropertyHandle>& PropertyHandle) const;
	
	/** @brief Toggles the range controls' expanded state for the given property. */
	void ToggleRandomRangeExpanded(const TSharedPtr<IPropertyHandle>& PropertyHandle);
	
	/** @brief Creates a button whose arrow reflects and toggles the expanded state of the range controls. */
	TSharedRef<SWidget> MakeRandomRangeToggleButton(const TSharedPtr<IPropertyHandle>& PropertyHandle);
	
	/** @brief Creates the Min and Max inputs with numeric formatting appropriate for the property type. */
	TSharedRef<SWidget> MakeRandomRangeControls(const TSharedPtr<IPropertyHandle>& PropertyHandle);
	
	/** @brief Creates a button that randomizes the property value and is enabled when the property supports randomization. */
	TSharedRef<SWidget> MakeRandomizeButton(const TSharedPtr<IPropertyHandle>& PropertyHandle, const TWeakPtr<IPropertyUtilities>& WeakPropertyUtilities);

	/** @brief Stores the numeric randomization bounds by property path key. */
	TMap<FString, FRandomNumericRange> RandomNumericRanges;
	
	/** @brief Tracks the property path keys whose range controls are expanded. */
	TSet<FString> ExpandedRandomRangeKeys;
};
