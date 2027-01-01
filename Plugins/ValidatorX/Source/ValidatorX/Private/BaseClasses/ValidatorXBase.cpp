#include "BaseClasses/ValidatorXBase.h"
#include "Settings/ValidatorXDeveloperSettings.h"
#include "Settings/ValidatorXProjectSettings.h"
#include "AssetRegistry/AssetData.h"
#include "Misc/DataValidation.h"

bool UValidatorXBase::IsEnabled() const
{
	const UValidatorXBase* CDO = GetClass()->GetDefaultObject<UValidatorXBase>();
	return CDO && !CDO->bIsConfigDisabled && !bIsConfigDisabled &&
		GetDefault<UValidatorXDeveloperSettings>()->IsValidatorEnabled(GetClass());
}

bool UValidatorXBase::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	if (!InAsset)
	{
		return false;
	}

	const FAssetData AssetData = InAssetData.IsValid() ? InAssetData : FAssetData(InAsset);
	return !GetDefault<UValidatorXProjectSettings>()->IsAssetExcluded(AssetData);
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

TSharedRef<FTokenizedMessage> UValidatorXBase::AddViolationMessage(FDataValidationContext& Context, EMessageSeverity::Type DefaultSeverity, const FText& MessageText) const
{
	switch (GetDefault<UValidatorXProjectSettings>()->GetValidatorSeverity(GetClass()))
	{
		case EValidatorXSeverity::Warning:
			return Context.AddMessage(EMessageSeverity::Warning, MessageText);

		case EValidatorXSeverity::Error:
			return Context.AddMessage(EMessageSeverity::Error, MessageText);

		default:
			return Context.AddMessage(DefaultSeverity, MessageText);
	}
}

EDataValidationResult UValidatorXBase::GetViolationResult() const
{
	const bool bBlocking = GetDefault<UValidatorXProjectSettings>()->GetValidatorSeverity(GetClass()) != EValidatorXSeverity::Warning;
	return bIsError && bBlocking ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}
