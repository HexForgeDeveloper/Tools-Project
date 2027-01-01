#include "BaseClasses/ValidatorXBase.h"
#include "Settings/ValidatorXDeveloperSettings.h"

bool UValidatorXBase::IsEnabled() const
{
	const UValidatorXBase* CDO = GetClass()->GetDefaultObject<UValidatorXBase>();
	return CDO && !CDO->bIsConfigDisabled && !bIsConfigDisabled &&
		GetDefault<UValidatorXDeveloperSettings>()->IsValidatorEnabled(GetClass());
}

void UValidatorXBase::ToggleValidationEnabled()
{
	SetValidationEnabled(!IsEnabled());
}

void UValidatorXBase::SetValidationEnabled(bool bEnabled)
{
	const UValidatorXBase* CDO = GetClass()->GetDefaultObject<UValidatorXBase>();
	if (!CDO || CDO->bIsConfigDisabled || bIsConfigDisabled)
	{
		UE_LOG(LogTemp, Warning, TEXT("Validator is disabled by config!"));
		return;
	}

	UValidatorXDeveloperSettings* Settings = GetMutableDefault<UValidatorXDeveloperSettings>();
	if (Settings->SetValidatorEnabled(GetClass(), bEnabled))
	{
		Settings->SaveConfig();
	}
}
