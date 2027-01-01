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
	 * @brief Finds calls whose names match the debug function patterns.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
