#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "EmptyBranchValidator.generated.h"

/**
 * @brief Flags Branch nodes with both execution outputs disconnected.
 * @details Both Then and Else pins must exist and be unconnected; one unused output alone is not a violation.
 */
UCLASS()
class VALIDATORX_API UEmptyBranchValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UEmptyBranchValidator();

	/**
	 * @brief Accepts ordinary Blueprints, excluding Animation Blueprints handled by the separate rule.
	 * @param InAssetData Asset metadata supplied by Data Validation.
	 * @param InAsset Loaded asset to inspect.
	 * @param InContext Validation context.
	 * @return True for an eligible non-animation Blueprint.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;

	/**
	 * @brief Finds Branch nodes with no connected Then or Else output.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid for a blocking violation; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
