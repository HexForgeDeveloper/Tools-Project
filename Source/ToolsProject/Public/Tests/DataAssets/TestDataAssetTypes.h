#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UObject/Object.h"
#include "TestDataAssetTypes.generated.h"

/** @brief Sample rarity values for manual editor inspection. */
UENUM(BlueprintType)
enum class EToolsTestRarity : uint8
{
	Common,
	Uncommon,
	Rare,
	Epic
};

/** @brief Sample equipment slots. */
UENUM(BlueprintType)
enum class EToolsTestEquipmentSlot : uint8
{
	Head,
	Chest,
	Legs,
	Hands
};

/** @brief Sample AI aggression policies. */
UENUM(BlueprintType)
enum class EToolsTestAggression : uint8
{
	Passive,
	Defensive,
	Aggressive
};

/** @brief Sample weather presets. */
UENUM(BlueprintType)
enum class EToolsTestWeather : uint8
{
	Clear,
	Cloudy,
	Rain,
	Snow
};

/** @brief Weighted loot entry with an optional asset reference. */
USTRUCT(BlueprintType)
struct TOOLSPROJECT_API FToolsTestLootEntry
{
	GENERATED_BODY()

	/** @brief Reward asset, resolved on demand. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TSoftObjectPtr<UDataAsset> Item;

	/** @brief Minimum reward count. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0"))
	int32 MinCount = 1;

	/** @brief Maximum reward count. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0"))
	int32 MaxCount = 3;

	/** @brief Relative selection weight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = "0"))
	float Weight = 1.0f;
};

/** @brief Nested quest objective for struct and array editing. */
USTRUCT(BlueprintType)
struct TOOLSPROJECT_API FToolsTestQuestObjective
{
	GENERATED_BODY()

	/** @brief Objective identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName ObjectiveId = TEXT("Explore");

	/** @brief Localized objective description. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FText Description = FText::FromString(TEXT("Explore the ruins."));

	/** @brief Required number of successful actions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest", meta = (ClampMin = "1"))
	int32 TargetCount = 1;
};

/** @brief Crafting ingredient for nested container editing. */
USTRUCT(BlueprintType)
struct TOOLSPROJECT_API FToolsTestCraftingIngredient
{
	GENERATED_BODY()

	/** @brief Inventory item identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting")
	FName ItemId = TEXT("IronOre");

	/** @brief Required item quantity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting", meta = (ClampMin = "1"))
	int32 Quantity = 2;

	/** @brief Whether crafting consumes this ingredient. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting")
	bool bConsume = true;
};

/** @brief Owned subobject for manual instanced-reference and JSON checks. */
UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class TOOLSPROJECT_API UToolsTestDataAssetModifier : public UObject
{
	GENERATED_BODY()

public:
	/** @brief Modifier identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier")
	FName ModifierId = TEXT("DamageBoost");

	/** @brief Modifier strength. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier", meta = (ClampMin = "0"))
	float Multiplier = 1.25f;

	/** @brief Additional editable numeric samples. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier")
	TArray<float> Samples = {0.25f, 0.5f, 1.0f};
};
