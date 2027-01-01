#include "BaseClasses/MaterialValidatorBase.h"

#include "Materials/Material.h"

bool UMaterialValidatorBase::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	return InAsset && InAsset->IsA<UMaterial>() && Super::CanValidateAsset_Implementation(InAssetData, InAsset, InContext);
}
