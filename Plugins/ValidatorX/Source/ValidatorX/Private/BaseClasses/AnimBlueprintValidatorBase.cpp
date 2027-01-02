#include "BaseClasses/AnimBlueprintValidatorBase.h"

#include "Animation/AnimBlueprint.h"

bool UAnimBlueprintValidatorBase::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	return InAsset && InAsset->IsA<UAnimBlueprint>() && Super::CanValidateAsset_Implementation(InAssetData, InAsset, InContext);
}
