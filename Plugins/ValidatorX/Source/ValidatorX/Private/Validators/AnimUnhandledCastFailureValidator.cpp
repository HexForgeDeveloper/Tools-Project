#include "Validators/AnimUnhandledCastFailureValidator.h"

#include "Animation/AnimBlueprint.h"

bool UAnimUnhandledCastFailureValidator::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	// Use the common Blueprint filter, not the ordinary Blueprint rule's animation exclusion.
	return InAsset && InAsset->IsA<UAnimBlueprint>() && UBlueprintValidatorBase::CanValidateAsset_Implementation(InAssetData, InAsset, InContext);
}
