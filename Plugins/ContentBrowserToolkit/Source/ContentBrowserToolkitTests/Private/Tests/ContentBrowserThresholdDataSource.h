// Copyright (c) 2026 DimAlek. All Rights Reserved.
#pragma once

#include "AssetRegistry/AssetData.h"
#include "ContentBrowserDataSource.h"
#include "ContentBrowserThresholdDataSource.generated.h"

/** @brief Supplies controlled metadata to real frontend filters without writing asset packages. */
UCLASS(Transient)

class UContentBrowserThresholdDataSource : public UContentBrowserDataSource
{
	GENERATED_BODY()
public:
	TOptional<int64> DiskSize;
	FAssetData Asset;

	/** @brief Returns a disk-size attribute only when the fixture has a known size. */
	virtual bool GetItemAttribute(const FContentBrowserItemData& Item, bool bIncludeMetaData, FName Key,
		FContentBrowserItemDataAttributeValue& Value) override;
	/** @brief Returns the fixture's saved registry metadata without loading a UObject asset. */
	virtual bool Legacy_TryGetAssetData(const FContentBrowserItemData& Item, FAssetData& OutAsset) override;
};
