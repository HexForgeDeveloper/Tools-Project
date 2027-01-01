#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "LocalVariableNeverUsedValidator.generated.h"

/**
 * @brief Flags local function variables with no matching Get or Set node.
 * @details Inspects the variable's own function graph by name; does not prove execution reachability.
 */
UCLASS()
class VALIDATORX_API ULocalVariableNeverUsedValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()
public:
	ULocalVariableNeverUsedValidator();

	/**
	 * @brief Finds local variables without a recognized use and offers navigation and confirmed deletion actions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
