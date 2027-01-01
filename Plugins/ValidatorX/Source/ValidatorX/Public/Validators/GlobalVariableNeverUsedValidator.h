#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "GlobalVariableNeverUsedValidator.generated.h"

/**
 * @brief Flags Blueprint member variables with no matching Get or Set node.
 * @details Variables marked ExposeOnSpawn, Config or Interp are exempt. References outside the inspected Blueprint are not analyzed.
 */
UCLASS()
class VALIDATORX_API UGlobalVariableNeverUsedValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UGlobalVariableNeverUsedValidator();

	/**
	 * @brief Finds member variables without a recognized use and offers navigation and confirmed deletion actions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
