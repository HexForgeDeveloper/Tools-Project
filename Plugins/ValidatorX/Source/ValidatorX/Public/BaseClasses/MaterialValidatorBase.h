#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/ValidatorXBase.h"
#include "MaterialValidatorBase.generated.h"

/**
 * @brief Common base for validators operating on loaded UMaterial assets.
 */
UCLASS(Abstract)
class VALIDATORX_API UMaterialValidatorBase : public UValidatorXBase
{
	GENERATED_BODY()

public:
	/**
	 * @brief Returns the Material category shown in the validator manager.
	 * @return Material.
	 */
	virtual FString GetTypeValidator() const override
	{
		return TEXT("Material");
	}

	/**
	 * @brief Filters loaded assets by UMaterial type and project exclusions.
	 * @param InAssetData Asset metadata supplied by the validation framework.
	 * @param InAsset Loaded object to inspect.
	 * @param InContext Validation context supplied by the framework.
	 * @return True for non-excluded loaded UMaterial assets; false otherwise.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;
};
