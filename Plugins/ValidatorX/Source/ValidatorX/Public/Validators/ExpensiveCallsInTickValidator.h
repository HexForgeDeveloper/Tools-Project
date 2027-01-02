#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "ExpensiveCallsInTickValidator.generated.h"

/**
 * @brief Reports known potentially expensive actor queries reachable from Blueprint Tick events.
 * @details Follows execution links within each graph from ReceiveTick and ReceiveTickAI.
 * Does not expand functions or macros, evaluate branch conditions, or measure runtime cost.
 */
UCLASS()
class VALIDATORX_API UExpensiveCallsInTickValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	/**
	 * @brief Reports each reachable actor query once and attaches a graph navigation action.
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context receiving findings and actions.
	 * @return Invalid for a blocking violation; Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
