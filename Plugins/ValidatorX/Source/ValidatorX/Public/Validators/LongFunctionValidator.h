#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "LongFunctionValidator.generated.h"

/**
 * @brief Flags Blueprint graphs exceeding the recommended node count.
 * @details Checks event, function, macro, delegate signature and intermediate generated graphs; counts non-null nodes except function entry and result. The default project limit is 200.
 */
UCLASS()
class VALIDATORX_API ULongFunctionValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	ULongFunctionValidator();

	/**
	 * @brief Reports graphs exceeding the configured counted node limit.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid for a blocking violation; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
