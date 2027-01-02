#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "UnusedNodeValidator.generated.h"

/**
 * @brief Flags Blueprint nodes that appear unused according to connection heuristics.
 * @details The shared implementation is reused by the Animation Blueprint rule. Skips comment nodes and nodes inside comment regions.
 * Checks events, pure/impure calls, macro instances, variable nodes and disconnected Sequence execution pins;
 * intentionally unused outputs of other node types are not treated as missing connections.
 */
UCLASS()
class VALIDATORX_API UUnusedNodeValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UUnusedNodeValidator();

	/**
	 * @brief Accepts ordinary Blueprints, excluding Animation Blueprints handled by the separate rule.
	 * @param InAssetData Asset metadata supplied by Data Validation.
	 * @param InAsset Loaded asset to inspect.
	 * @param InContext Validation context.
	 * @return True for an eligible non-animation Blueprint.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;

	/**
	 * @brief Reports apparently unused nodes and offers navigation; invoking the action annotates the node.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid for a blocking violation; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
