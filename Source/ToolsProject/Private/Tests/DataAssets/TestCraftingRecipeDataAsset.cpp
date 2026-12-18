#include "Tests/DataAssets/TestCraftingRecipeDataAsset.h"


UToolsCraftingRecipeDataAsset::UToolsCraftingRecipeDataAsset()
{
	RecipeId = TEXT("IronSword");
	Ingredients = {};
	Result = {};
	CraftTime = 4.5f;
	RequiredLevel = 3;
	bUnlockedByDefault = true;
	Ingredients.AddDefaulted();
	Ingredients.AddDefaulted();
	Ingredients[1].ItemId = TEXT("Wood");
	Ingredients[1].Quantity = 4;
}
