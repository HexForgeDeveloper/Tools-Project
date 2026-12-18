#include "Tests/DataAssets/TestAbilityDataAsset.h"

#include "Animation/AnimMontage.h"

UToolsAbilityDataAsset::UToolsAbilityDataAsset()
{
	AbilityId = TEXT("Blink");
	EnergyCost = 18.75;
	Cooldown = 6.5f;
	EffectColor = FLinearColor(0.1f, 0.6f, 1.0f, 1.0f);
	Tags = {TEXT("Movement"), TEXT("Magic"), TEXT("Instant")};
	CastAnimation = {};
}
