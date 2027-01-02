#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "BranchConditionValidator.generated.h"

/**
 * @brief Flags Branch nodes whose condition input is not connected.
 * @details Checks all Blueprint graphs, regardless of execution reachability; the node default may be intentional.
 */
UCLASS()
class VALIDATORX_API UBranchConditionValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UBranchConditionValidator();

	/**
	 * @brief Accepts ordinary Blueprints, excluding Animation Blueprints handled by the separate rule.
	 * @param InAssetData Asset metadata supplied by Data Validation.
	 * @param InAsset Loaded asset to inspect.
	 * @param InContext Validation context.
	 * @return True for an eligible non-animation Blueprint.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;

	/**
	 * @brief Finds Branch nodes with an unconnected condition pin.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid for a blocking violation; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
