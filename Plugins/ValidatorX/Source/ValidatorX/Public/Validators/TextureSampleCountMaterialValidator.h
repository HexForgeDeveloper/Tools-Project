#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/MaterialValidatorBase.h"
#include "TextureSampleCountMaterialValidator.generated.h"

/**
 * @brief Flags materials exceeding the recommended texture sample expression count.
 * @details Counts UMaterialExpressionTextureSample expressions; the default project limit is 16. This is a graph-level heuristic, not a platform-specific sampler or shader instruction count.
 */
UCLASS()
class VALIDATORX_API UTextureSampleCountMaterialValidator : public UMaterialValidatorBase
{
	GENERATED_BODY()

public:
	UTextureSampleCountMaterialValidator();

	/**
	 * @brief Reports materials exceeding the configured texture sample expression limit.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a UMaterial.
	 * @param Context Validation context for reporting findings and material navigation.
	 * @return EDataValidationResult::Invalid for a blocking violation; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
