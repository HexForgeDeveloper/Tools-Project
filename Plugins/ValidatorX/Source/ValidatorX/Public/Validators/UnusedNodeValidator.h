#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "UnusedNodeValidator.generated.h"

/**
 * @brief Flags Blueprint nodes that appear unused according to connection heuristics.
 * @details Skips comment nodes and nodes inside comment regions. Applies different checks to events, pure/impure calls, macro instances and variable nodes; not full reachability analysis.
 */
UCLASS()
class VALIDATORX_API UUnusedNodeValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UUnusedNodeValidator();

	/**
	 * @brief Reports apparently unused nodes and offers navigation; invoking the action annotates the node.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
