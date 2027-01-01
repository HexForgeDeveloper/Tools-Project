#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "DeadBranchValidator.generated.h"

/**
 * @brief Flags potentially dead conditional branches in Blueprint graphs.
 * @details Checks literal conditions, variable conditions without a matching Set in the Blueprint or its parents, and disconnected Then/Else paths. This is a static heuristic, not runtime reachability proof.
 */
UCLASS()
class VALIDATORX_API UDeadBranchValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UDeadBranchValidator();

	/**
	 * @brief Reports suspected dead branches and offers navigation and confirmed deletion actions.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
