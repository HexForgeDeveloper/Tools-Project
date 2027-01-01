#include "Settings/ValidatorXDeveloperSettings.h"
#include "BaseClasses/ValidatorXBase.h"

bool UValidatorXDeveloperSettings::IsValidatorEnabled(const UClass* ValidatorClass) const
{
	return ValidatorClass && EnabledValidators.Contains(TSoftClassPtr<UValidatorXBase>(ValidatorClass));
}

bool UValidatorXDeveloperSettings::SetValidatorEnabled(const UClass* ValidatorClass, bool bEnabled)
{
	if (!ValidatorClass || !ValidatorClass->IsChildOf(UValidatorXBase::StaticClass()) || ValidatorClass->HasAnyClassFlags(CLASS_Abstract))
	{
		return false;
	}

	const TSoftClassPtr<UValidatorXBase> ClassPath(ValidatorClass);
	if (bEnabled)
	{
		if (EnabledValidators.Contains(ClassPath))
		{
			return false;
		}

		EnabledValidators.Add(ClassPath);
		return true;
	}

	return EnabledValidators.Remove(ClassPath) > 0;
}
