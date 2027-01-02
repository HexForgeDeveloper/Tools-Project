#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "AnimBlueprintValidatorBase.generated.h"

/** @brief Common base for rules that require a loaded Animation Blueprint. */
UCLASS(Abstract)
class VALIDATORX_API UAnimBlueprintValidatorBase : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	/** @brief Returns the Animation Blueprint category in the validator manager. */
	virtual FString GetTypeValidator() const override
	{
		return TEXT("Animation Blueprint");
	}

	/**
	 * @brief Restricts this rule to Animation Blueprints and applies inherited project exclusions.
	 * @param InAssetData Asset metadata supplied by Data Validation.
	 * @param InAsset Loaded object to inspect.
	 * @param InContext Validation context supplied by the framework.
	 * @return True for an eligible Animation Blueprint.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;
};
