#pragma once

#include "CoreMinimal.h"
#include "EditorValidatorBase.h"
#include "Interface/ValidatorToggleInterface.h"
#include "ValidatorXBase.generated.h"

/**
 * @brief Common editor validator base with class-wide enable state.
 * @details All instances of a concrete validator read the state from its class default object (CDO).
 */
UCLASS(Abstract)
class VALIDATORX_API UValidatorXBase : public UEditorValidatorBase, public IValidatorToggleInterface
{
	GENERATED_BODY()

public:
	/**
	 * @brief Initializes the validator as enabled.
	 */
	UValidatorXBase();

	/**
	 * @brief Returns the validator category displayed in the manager.
	 * @return Asset by default; derived bases may override the category.
	 */
	virtual FString GetTypeValidator() const
	{
		return TEXT("Asset");
	}

	/**
	 * @brief Tests the class-wide enable state and the instance configuration lock.
	 * @return True when the CDO is enabled and configuration does not disable this validator.
	 */
	virtual bool IsEnabled() const override;

#pragma region IValidatorToggleInterface
	/**
	 * @brief Requests the opposite of the current effective enable state.
	 */
	virtual void ToggleValidationEnabled() override;
	/**
	 * @brief Updates the CDO enable state unless configuration disables the validator.
	 * @param bEnabled Desired enable state for all instances of this validator class.
	 * @note The current implementation calls SaveConfig, but bIsEnabled is not a config property in UE 5.8.
	 */
	virtual void SetValidationEnabled(bool bEnabled) override;
#pragma endregion

protected:
	/**
	 * @brief Tracks whether the current validation found a violation.
	 */
	bool bIsError = false;
};
