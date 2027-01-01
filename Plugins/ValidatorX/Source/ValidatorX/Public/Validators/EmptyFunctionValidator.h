#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "EmptyFunctionValidator.generated.h"

/**
 * @brief Flags local Blueprint function graphs with no substantive nodes.
 * @details Ignores function entry/result nodes and the user construction script; this is a node-count heuristic.
 */
UCLASS()
class VALIDATORX_API UEmptyFunctionValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()
public:
	UEmptyFunctionValidator();

	/**
	 * @brief Finds empty function graphs and offers navigation and confirmed deletion actions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
