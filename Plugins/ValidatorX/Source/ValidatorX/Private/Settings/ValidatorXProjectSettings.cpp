#include "Settings/ValidatorXProjectSettings.h"

#include "AssetRegistry/AssetData.h"
#include "BaseClasses/ValidatorXBase.h"
#include "Misc/Paths.h"

bool UValidatorXProjectSettings::IsAssetExcluded(const FAssetData& AssetData) const
{
	if (!AssetData.IsValid())
	{
		return false;
	}

	const FSoftObjectPath AssetPath = AssetData.GetSoftObjectPath();
	if (IgnoredAssets.Contains(TSoftObjectPtr<UObject>(AssetPath)))
	{
		return true;
	}

	const FString PackagePath = AssetData.PackagePath.ToString();
	for (const FDirectoryPath& Directory : IgnoredFolders)
	{
		FString Folder = Directory.Path.TrimStartAndEnd();
		FPaths::NormalizeDirectoryName(Folder);
		if (Folder.IsEmpty() || Folder == TEXT("/") || !Folder.StartsWith(TEXT("/")))
		{
			continue;
		}

		// Match a complete path segment, not a similarly named sibling directory.
		if (PackagePath.Equals(Folder, ESearchCase::IgnoreCase) || PackagePath.StartsWith(Folder + TEXT("/"), ESearchCase::IgnoreCase))
		{
			return true;
		}
	}

	return false;
}

EValidatorXSeverity UValidatorXProjectSettings::GetValidatorSeverity(const UClass* ValidatorClass) const
{
	if (ValidatorClass)
	{
		if (const EValidatorXSeverity* Severity = SeverityOverrides.Find(TSoftClassPtr<UValidatorXBase>(ValidatorClass)))
		{
			return *Severity;
		}
	}

	return EValidatorXSeverity::Default;
}
