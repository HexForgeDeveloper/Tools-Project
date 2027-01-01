#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "UnboundEventDispatcherValidator.generated.h"

/**
 * @brief Flags locally declared dispatchers with no recognized delegate operation.
 * @details Treats matching Add, Remove, Call or Assign delegate nodes by property name as usage; does not analyze other Blueprints.
 */
UCLASS()
class VALIDATORX_API UUnboundEventDispatcherValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UUnboundEventDispatcherValidator();

	/**
	 * @brief Finds dispatchers with no recognized local use and offers navigation and confirmed deletion actions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
