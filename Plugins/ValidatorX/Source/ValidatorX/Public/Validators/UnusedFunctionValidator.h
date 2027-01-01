#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "UnusedFunctionValidator.generated.h"

/**
 * @brief Flags local functions with no matching calls in the inspected graphs.
 * @details Excludes the user construction script. Searches other local graphs and discoverable child Blueprints by function name; this is not a project-wide reference analysis.
 */
UCLASS()
class VALIDATORX_API UUnusedFunctionValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()
public:
	UUnusedFunctionValidator();

	/**
	 * @brief Finds functions with no recognized reference and offers navigation and confirmed deletion actions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
