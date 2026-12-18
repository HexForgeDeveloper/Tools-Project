#include "Tests/DataAssets/TestInventoryItemDataAsset.h"

#include "Engine/Texture2D.h"

UToolsInventoryItemDataAsset::UToolsInventoryItemDataAsset()
{
	ItemId = TEXT("HealthPotion");
	DisplayName = FText::FromString(TEXT("Health Potion"));
	Description = FText::FromString(TEXT("Restores health when consumed."));
	Rarity = EToolsTestRarity::Uncommon;
	Price = 35;
	Weight = 0.25f;
	bStackable = true;
	MaxStack = 10;
}
