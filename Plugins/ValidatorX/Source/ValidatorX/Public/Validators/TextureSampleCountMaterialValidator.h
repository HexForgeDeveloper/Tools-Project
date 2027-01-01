#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/MaterialValidatorBase.h"
#include "TextureSampleCountMaterialValidator.generated.h"

/**
 * @brief Flags materials exceeding the recommended texture sample expression count.
 * @details Counts UMaterialExpressionTextureSample expressions; the limit is 16. This is a graph-level heuristic, not a platform-specific sampler or shader instruction count.
 */
UCLASS()
class VALIDATORX_API UTextureSampleCountMaterialValidator : public UMaterialValidatorBase
{
	GENERATED_BODY()

public:
	UTextureSampleCountMaterialValidator();

	/**
	 * @brief Reports materials containing more than 16 texture sample expressions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a UMaterial.
	 * @param Context Validation context for reporting findings and material navigation.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
