#pragma once

#include "CoreMinimal.h"
#include "Validators/UnusedNodeValidator.h"
#include "UnusedAnimNodeValidator.generated.h"

/**
 * @brief Applies the shared unused-node checks only to Animation Blueprints.
 * @details The concrete class has independent dashboard and severity preferences.
 */
UCLASS()
class VALIDATORX_API UUnusedAnimNodeValidator : public UUnusedNodeValidator
{
	GENERATED_BODY()

public:
	/** @brief Returns the Animation Blueprint category in the validator manager. */
	virtual FString GetTypeValidator() const override
	{
		return TEXT("Animation Blueprint");
	}

	/**
	 * @brief Accepts Animation Blueprints and applies the shared asset exclusions.
	 * @param InAssetData Asset metadata supplied by Data Validation.
	 * @param InAsset Loaded asset to inspect.
	 * @param InContext Validation context.
	 * @return True for an eligible Animation Blueprint.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;
};
