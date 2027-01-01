#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/MaterialValidatorBase.h"
#include "TranslucentMaterialValidator.generated.h"

/**
 * @brief Flags materials using a blend mode other than Opaque or Masked.
 * @details Reports all other blend modes for review; does not measure overdraw or sorting cost.
 */
UCLASS()
class VALIDATORX_API UTranslucentMaterialValidator : public UMaterialValidatorBase
{
	GENERATED_BODY()

public:
	UTranslucentMaterialValidator();

	/**
	 * @brief Checks the material blend mode and reports non-Opaque/non-Masked modes.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a UMaterial.
	 * @param Context Validation context for reporting findings and material navigation.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
