#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ValidatorToggleInterface.generated.h"

/**
 * @brief Unreal reflection wrapper for the validator toggle interface.
 */
UINTERFACE(MinimalAPI)
class UValidatorToggleInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * @brief Defines operations for requesting changes to a validator's enabled state.
 */
class VALIDATORX_API IValidatorToggleInterface
{
	GENERATED_BODY()

public:
	/**
	 * @brief Requests the opposite of the current enabled state.
	 */
	virtual void ToggleValidationEnabled() = 0;

	/**
	 * @brief Requests an explicit enabled state.
	 * @param bEnabled True to enable validation; false to disable it.
	 */
	virtual void SetValidationEnabled(bool bEnabled) = 0;
};
