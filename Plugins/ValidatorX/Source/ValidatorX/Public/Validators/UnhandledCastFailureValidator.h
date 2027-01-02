#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "UnhandledCastFailureValidator.generated.h"

/**
 * @brief Flags dynamic casts with a connected success path and an unconnected Cast Failed output.
 * @details Requires both the successful path to be connected and the failure pin to exist; does not infer failure handling elsewhere.
 */
UCLASS()
class VALIDATORX_API UUnhandledCastFailureValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UUnhandledCastFailureValidator();

	/**
	 * @brief Accepts ordinary Blueprints, excluding Animation Blueprints handled by the separate rule.
	 * @param InAssetData Asset metadata supplied by Data Validation.
	 * @param InAsset Loaded asset to inspect.
	 * @param InContext Validation context.
	 * @return True for an eligible non-animation Blueprint.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;

	/**
	 * @brief Finds dynamic casts that match the unhandled failure-pin pattern.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid for a blocking violation; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
