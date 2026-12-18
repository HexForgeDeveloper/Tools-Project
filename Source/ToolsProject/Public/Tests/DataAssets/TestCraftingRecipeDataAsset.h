#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestCraftingRecipeDataAsset.generated.h"

/** @brief Crafting sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - CraftingRecipe"))
class TOOLSPROJECT_API UToolsCraftingRecipeDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsCraftingRecipeDataAsset();

	/** @brief Crafting recipe identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting")
	FName RecipeId;

	/** @brief Required ingredients. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting")
	TArray<FToolsTestCraftingIngredient> Ingredients;

	/** @brief Crafted item asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting")
	TSoftObjectPtr<UDataAsset> Result;

	/** @brief Crafting duration. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting", meta = (ClampMin="0"))
	float CraftTime;

	/** @brief Required crafting level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting", meta = (ClampMin="1"))
	int32 RequiredLevel;

	/** @brief Whether the recipe starts unlocked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting")
	bool bUnlockedByDefault;
};
