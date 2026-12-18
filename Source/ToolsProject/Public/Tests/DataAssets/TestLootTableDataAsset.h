#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestLootTableDataAsset.generated.h"

/** @brief Loot sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - LootTable"))
class TOOLSPROJECT_API UToolsLootTableDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsLootTableDataAsset();

	/** @brief Weighted reward entries. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TArray<FToolsTestLootEntry> Entries;

	/** @brief Number of reward rolls. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin="1"))
	int32 RollCount;

	/** @brief Probability of a drop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin="0", ClampMax="1"))
	float DropChance;

	/** @brief Whether one roll may repeat an item. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	bool bAllowDuplicates;

	/** @brief Seed for deterministic samples. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	int32 RandomSeed;
};
