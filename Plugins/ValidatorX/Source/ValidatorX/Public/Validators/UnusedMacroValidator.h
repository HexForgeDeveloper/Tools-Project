#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "UnusedMacroValidator.generated.h"

/**
 * @brief Flags local macro graphs without a matching instance in another local graph.
 * @details Compares macro graph identity, excludes the macro's own graph, and does not search other Blueprint assets.
 */
UCLASS()
class VALIDATORX_API UUnusedMacroValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UUnusedMacroValidator();

	/**
	 * @brief Finds macros with no recognized local instance and offers navigation and confirmed deletion actions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
