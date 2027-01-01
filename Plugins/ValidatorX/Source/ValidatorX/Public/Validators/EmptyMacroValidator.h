#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "EmptyMacroValidator.generated.h"

/**
 * @brief Flags local Blueprint macro graphs with no nodes other than tunnel nodes.
 * @details Counts all non-null, non-tunnel nodes; empty macros may still have callers.
 */
UCLASS()
class VALIDATORX_API UEmptyMacroValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UEmptyMacroValidator();

	/**
	 * @brief Finds empty macro graphs and offers navigation and confirmed deletion actions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
