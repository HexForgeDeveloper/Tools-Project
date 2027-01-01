// Copyright (c) 2026 DimAlek. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "DefaultAssignmentValidator.generated.h"

/**
 * @brief Flags variable assignments whose literal input equals the class default value.
 * @details Compares an unconnected Set pin's text against the generated class default object. A matching value can be an intentional reset; removal is not guaranteed safe.
 */
UCLASS()
class VALIDATORX_API UDefaultAssignmentValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()
public:
	UDefaultAssignmentValidator();

	/**
	 * @brief Finds variable Set nodes whose literal input matches the property default.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
