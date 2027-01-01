#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "TickUsageValidator.generated.h"

/**
 * @brief Flags Tick and AI Tick events with connected execution outputs.
 * @details Matches ReceiveTick and ReceiveTickAI by name; does not estimate the cost of the connected logic.
 */
UCLASS()
class VALIDATORX_API UTickUsageValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UTickUsageValidator();

	/**
	 * @brief Finds connected Tick events and reports them for review.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
