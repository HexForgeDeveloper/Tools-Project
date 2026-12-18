#include "Tests/DataAssets/TestInstancedObjectsDataAsset.h"


UToolsInstancedObjectsDataAsset::UToolsInstancedObjectsDataAsset()
{
	ProfileName = TEXT("Berserker");
	BaseMultiplier = 1.5f;
	PrimaryModifier = CreateDefaultSubobject<UToolsTestDataAssetModifier>(TEXT("PrimaryModifier"));
	UToolsTestDataAssetModifier* Secondary = CreateDefaultSubobject<UToolsTestDataAssetModifier>(TEXT("SecondaryModifier"));
	Secondary->ModifierId = TEXT("SpeedBoost");
	Secondary->Multiplier = 1.1f;
	AdditionalModifiers.Add(Secondary);
}
