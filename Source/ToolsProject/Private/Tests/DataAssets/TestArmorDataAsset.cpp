#include "Tests/DataAssets/TestArmorDataAsset.h"


UToolsArmorDataAsset::UToolsArmorDataAsset()
{
	Slot = EToolsTestEquipmentSlot::Chest;
	Defense = 42;
	Resistances = {{TEXT("Fire"), 0.25f}, {TEXT("Ice"), 0.1f}, {TEXT("Poison"), 0.4f}};
	bHeavy = true;
	Tint = FLinearColor(0.12f, 0.18f, 0.22f, 1.0f);
}
