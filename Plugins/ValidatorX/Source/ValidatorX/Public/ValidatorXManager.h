#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/ValidatorXBase.h"

/**
 * @brief Maintains weak references to registered ValidatorX class default objects.
 * @details Registration does not own validators; expired references are removed during access.
 */
class VALIDATORX_API FValidatorXManager
{
	FValidatorXManager() {}

	FValidatorXManager(const FValidatorXManager&) = delete;
	FValidatorXManager& operator=(const FValidatorXManager&) = delete;

public:
	/**
	 * @brief Returns the process-local manager singleton.
	 */
	static FValidatorXManager& Get()
	{
		static FValidatorXManager Instance;
		return Instance;
	}

	/**
	 * @brief Registers a validator class default object once per concrete class.
	 * @param Validator Any instance of the validator class to register.
	 */
	void RegisterValidator(UValidatorXBase* Validator);
	/**
	 * @brief Requests the same state for all registered validators.
	 * @param bEnabled Desired enabled state; configuration-disabled validators may reject it.
	 */
	void SetAllValidatorsEnabled(bool bEnabled);

	/**
	 * @brief Returns the registered class default objects after removing expired references.
	 * @return Reference to the manager-owned list; callers must not retain it across mutations.
	 */
	const TArray<TWeakObjectPtr<UValidatorXBase>>& GetValidators();

private:
	/**
	 * @brief Removes expired weak references from the registry.
	 */
	void CompactValidators();

	TArray<TWeakObjectPtr<UValidatorXBase>> Validators;
};
