#include "BaseClasses/BlueprintValidatorBase.h"

#include "Engine/Blueprint.h"

bool UBlueprintValidatorBase::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	return InAsset && InAsset->IsA<UBlueprint>() && Super::CanValidateAsset_Implementation(InAssetData, InAsset, InContext);
}
