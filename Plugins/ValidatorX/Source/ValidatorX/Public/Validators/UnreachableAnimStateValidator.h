#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/AnimBlueprintValidatorBase.h"
#include "UnreachableAnimStateValidator.generated.h"

/**
 * @brief Reports Animation State Machine states with no structural path from Entry.
 * @details Resolves direct and aliased transitions and traverses conduits without evaluating rule graphs.
 * Skips incomplete machines and unsupported bidirectional transitions to avoid duplicating compiler diagnostics.
 */
UCLASS()
class VALIDATORX_API UUnreachableAnimStateValidator : public UAnimBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	/**
	 * @brief Reports each unreachable animation state once, with a navigation action.
	 * @param InAssetData Asset metadata supplied by Data Validation.
	 * @param InAsset Loaded Animation Blueprint.
	 * @param Context Validation context receiving findings.
	 * @return Invalid for a blocking violation, Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
