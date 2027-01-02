#pragma once

#include "CoreMinimal.h"
#include "Validators/UnhandledCastFailureValidator.h"
#include "AnimUnhandledCastFailureValidator.generated.h"

/**
 * @brief Reports dynamic casts with an unhandled failure path in Animation Blueprints.
 * @details Inherits the shared analysis with independent dashboard and severity preferences.
 */
UCLASS()
class VALIDATORX_API UAnimUnhandledCastFailureValidator : public UUnhandledCastFailureValidator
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
