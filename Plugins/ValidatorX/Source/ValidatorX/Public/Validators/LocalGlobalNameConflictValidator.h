#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "LocalGlobalNameConflictValidator.generated.h"

/**
 * @brief Flags function-local variables whose names match Blueprint member variables.
 * @details Compares local variable names with NewVariables declared on the current Blueprint, not inherited members.
 */
UCLASS()
class VALIDATORX_API ULocalGlobalNameConflictValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	ULocalGlobalNameConflictValidator();

	/**
	 * @brief Finds local/member name conflicts and offers navigation and a confirmed rename action.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
