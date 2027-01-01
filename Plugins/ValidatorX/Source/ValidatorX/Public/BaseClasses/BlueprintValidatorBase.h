#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/ValidatorXBase.h"
#include "BlueprintValidatorBase.generated.h"

/**
 * @brief Common base for validators operating on loaded UBlueprint assets.
 */
UCLASS(Abstract)
class VALIDATORX_API UBlueprintValidatorBase : public UValidatorXBase
{
	GENERATED_BODY()

public:
	/**
	 * @brief Returns the Blueprint category shown in the validator manager.
	 * @return Blueprint.
	 */
	virtual FString GetTypeValidator() const override
	{
		return TEXT("Blueprint");
	}

	/**
	 * @brief Filters loaded assets by UBlueprint type and project exclusions.
	 * @param InAssetData Asset metadata supplied by the validation framework.
	 * @param InAsset Loaded object to inspect.
	 * @param InContext Validation context supplied by the framework.
	 * @return True for non-excluded loaded UBlueprint assets; false otherwise.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;
};
