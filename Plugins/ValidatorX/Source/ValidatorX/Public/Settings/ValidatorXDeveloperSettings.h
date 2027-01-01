#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPtr.h"
#include "ValidatorXDeveloperSettings.generated.h"

class UValidatorXBase;

/**
 * @brief Per-user, per-project preferences for ValidatorX.
 * @details An empty enabled list preserves the default of all validators being disabled.
 */
UCLASS(Config = EditorPerProjectUserSettings, meta = (DisplayName = "ValidatorX"))
class VALIDATORX_API UValidatorXDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** @brief Places ValidatorX in Editor Preferences rather than Project Settings. */
	virtual FName GetContainerName() const override { return TEXT("Editor"); }

	/** @brief Groups these preferences with editor plugins. */
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	/** @brief Returns the preferences section identifier. */
	virtual FName GetSectionName() const override { return TEXT("ValidatorX"); }

	/**
	 * @brief Reads the saved preference for a validator class without loading assets.
	 * @param ValidatorClass Concrete validator class to look up.
	 * @return True when the class is in the enabled list.
	 */
	[[nodiscard]] bool IsValidatorEnabled(const UClass* ValidatorClass) const;

	/**
	 * @brief Updates the enabled list without writing configuration.
	 * @param ValidatorClass Concrete validator class to update.
	 * @param bEnabled Desired preference.
	 * @return True when the list changed; the caller can then save it.
	 */
	bool SetValidatorEnabled(const UClass* ValidatorClass, bool bEnabled);

private:
	/** @brief Validator classes enabled by this user in the current project. */
	UPROPERTY(EditAnywhere, Config, Category = "Validators")
	TArray<TSoftClassPtr<UValidatorXBase>> EnabledValidators;
};
