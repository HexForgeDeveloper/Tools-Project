#pragma once

#include "CoreMinimal.h"
#include "EditorValidatorBase.h"
#include "Interface/ValidatorToggleInterface.h"
#include "ValidatorXBase.generated.h"

/**
 * @brief Common editor validator base with class-wide user preferences.
 * @details All instances share the preference of their concrete class; the engine config lock takes precedence.
 */
UCLASS(Abstract)
class VALIDATORX_API UValidatorXBase : public UEditorValidatorBase, public IValidatorToggleInterface
{
	GENERATED_BODY()

public:
	/**
	 * @brief Returns the validator category displayed in the manager.
	 * @return Asset by default; derived bases may override the category.
	 */
	virtual FString GetTypeValidator() const
	{
		return TEXT("Asset");
	}

	/**
	 * @brief Tests the saved class preference and the engine configuration lock.
	 * @return True when the class is enabled in preferences and configuration permits validation.
	 */
	virtual bool IsEnabled() const override;

	/**
	 * @brief Applies shared project asset exclusions to all ValidatorX rules.
	 * @param InAssetData Asset metadata supplied by the validation framework.
	 * @param InAsset Loaded asset; null assets are not eligible.
	 * @param InContext Validation context supplied by the framework.
	 * @return True when the asset is loaded and not excluded.
	 */
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;

#pragma region IValidatorToggleInterface
	/**
	 * @brief Requests the opposite of the current effective enable state.
	 */
	virtual void ToggleValidationEnabled() override;
	/**
	 * @brief Updates and saves the class preference unless configuration disables the validator.
	 * @param bEnabled Desired enable state for all instances of this validator class.
	 */
	virtual void SetValidationEnabled(bool bEnabled) override;
#pragma endregion

protected:
	/**
	 * @brief Adds a violation using the project severity override, preserving message tokens.
	 * @param Context Validation context receiving the issue.
	 * @param DefaultSeverity Historical diagnostic severity of this rule.
	 * @param MessageText Human-readable violation description.
	 * @return Message for attaching the existing navigation actions.
	 */
	TSharedRef<FTokenizedMessage> AddViolationMessage(FDataValidationContext& Context, EMessageSeverity::Type DefaultSeverity, const FText& MessageText) const;

	/**
	 * @brief Resolves the result from detected violations and project Severity.
	 * @return Invalid for a blocking violation, Valid otherwise.
	 */
	[[nodiscard]] EDataValidationResult GetViolationResult() const;

	/**
	 * @brief Tracks whether the current validation found a violation.
	 */
	bool bIsError = false;
};
