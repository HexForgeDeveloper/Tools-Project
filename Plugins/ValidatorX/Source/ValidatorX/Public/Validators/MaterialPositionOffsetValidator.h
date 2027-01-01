#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/MaterialValidatorBase.h"
#include "MaterialPositionOffsetValidator.generated.h"

/**
 * @brief Flags materials with World Position Offset or Pixel Depth Offset inputs connected.
 * @details Checks the presence of linked expressions, not actual shader execution cost or bounds.
 */
UCLASS()
class VALIDATORX_API UMaterialPositionOffsetValidator : public UMaterialValidatorBase
{
	GENERATED_BODY()

public:
	UMaterialPositionOffsetValidator();

	/**
	 * @brief Checks material position/depth inputs and reports linked expressions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a UMaterial.
	 * @param Context Validation context for reporting findings and material navigation.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
