#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/MaterialValidatorBase.h"
#include "TwoSidedMaterialValidator.generated.h"

/**
 * @brief Flags materials marked as two-sided.
 * @details This is a review heuristic; two-sided shading may be required by the asset.
 */
UCLASS()
class VALIDATORX_API UTwoSidedMaterialValidator : public UMaterialValidatorBase
{
	GENERATED_BODY()

public:
	UTwoSidedMaterialValidator();

	/**
	 * @brief Checks whether the material is two-sided.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a UMaterial.
	 * @param Context Validation context for reporting findings and material navigation.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
