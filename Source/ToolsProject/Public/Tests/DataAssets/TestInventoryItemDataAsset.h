#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestInventoryItemDataAsset.generated.h"

/** @brief Inventory sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - InventoryItem"))
class TOOLSPROJECT_API UToolsInventoryItemDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsInventoryItemDataAsset();

	/** @brief Stable inventory identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	FName ItemId;

	/** @brief Localized item name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	FText DisplayName;

	/** @brief Localized item description. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	FText Description;

	/** @brief Item rarity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	EToolsTestRarity Rarity;

	/** @brief Purchase price. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (ClampMin="0"))
	int32 Price;

	/** @brief Weight in inventory. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (ClampMin="0"))
	float Weight;

	/** @brief Whether multiple items may share a slot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	bool bStackable;

	/** @brief Maximum stack size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (ClampMin="1"))
	int32 MaxStack;
};
