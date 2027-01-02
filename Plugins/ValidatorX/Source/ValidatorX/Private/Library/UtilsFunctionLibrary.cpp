#include "Library/UtilsFunctionLibrary.h"

#include "BaseClasses/ValidatorXBase.h"

FString FUtilsFunctionLibrary::AddSpacesBeforeUppercase(const FString& Input)
{
	FString Result;
	Result.Reserve(Input.Len() * 2);

	for (int32 i = 0; i < Input.Len(); ++i)
	{
		const TCHAR Char = Input[i];
		if (i > 0 && FChar::IsUpper(Char) && !FChar::IsWhitespace(Input[i - 1]))
		{
			Result += TEXT(" ");
		}
		Result += Char;
	}

	return Result;
}

FString FUtilsFunctionLibrary::GetValidatorDisplayName(const UValidatorXBase* Validator)
{
	if (!Validator)
	{
		return FString();
	}

	FString CleanName = Validator->GetName();
	int32 UnderscoreIndex;
	if (CleanName.FindLastChar('_', UnderscoreIndex) && CleanName.Mid(UnderscoreIndex + 1).IsNumeric())
	{
		CleanName = CleanName.Left(UnderscoreIndex);
	}
	if (CleanName.StartsWith(TEXT("Default__")))
	{
		CleanName.RightChopInline(9);
	}
	return AddSpacesBeforeUppercase(CleanName);
}

TArray<FString> FUtilsFunctionLibrary::GetValidatorTypes(const TArray<TWeakObjectPtr<UValidatorXBase>>& Validators)
{
	TArray<FString> Types;
	for (const TWeakObjectPtr<UValidatorXBase>& Validator : Validators)
	{
		if (const UValidatorXBase* Rule = Validator.Get())
		{
			const FString Type = Rule->GetTypeValidator();
			if (!Type.IsEmpty())
			{
				Types.AddUnique(Type);
			}
		}
	}
	Types.Sort();
	return Types;
}

bool FUtilsFunctionLibrary::MatchesValidatorFilter(const UValidatorXBase* Validator, const FString& Type, const FString& Search)
{
	if (!Validator)
	{
		return false;
	}
	const FString ValidatorType = Validator->GetTypeValidator();
	if (!Type.IsEmpty() && ValidatorType != Type)
	{
		return false;
	}
	return Search.IsEmpty()
		|| GetValidatorDisplayName(Validator).Contains(Search, ESearchCase::IgnoreCase)
		|| ValidatorType.Contains(Search, ESearchCase::IgnoreCase);
}
