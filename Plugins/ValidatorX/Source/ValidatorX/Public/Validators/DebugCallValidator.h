#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "DebugCallValidator.generated.h"

/**
 * @brief Flags debug-like Blueprint function calls.
 * @details Matches PrintString, PrintText and names starting with DrawDebug; function identity and execution reachability are not checked.
 */
UCLASS()
class VALIDATORX_API UDebugCallValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UDebugCallValidator();

	/**
	 * @brief Accepts ordinary Blueprints, excluding Animation Blueprints handled by the separate rule.
	 * @param InAssetData Asset metadata supplied by Data Validation.
	 * @param InAsset Loaded asset to inspect.
	 * @param InContext Validation context.
	 * @return True for an eligible non-animation Blueprint.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;

	/**
	 * @brief Finds calls whose names match the debug function patterns.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid for a blocking violation; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
