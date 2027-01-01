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
	 * @brief Finds Branch nodes with no connected Then or Else output.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
