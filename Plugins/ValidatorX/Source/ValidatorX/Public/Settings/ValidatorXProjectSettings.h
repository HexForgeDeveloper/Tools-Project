#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPtr.h"
#include "ValidatorXProjectSettings.generated.h"

class UValidatorXBase;
struct FAssetData;

/**
 * @brief Project override for a validator's diagnostic and validation result.
 */
UENUM()
enum class EValidatorXSeverity : uint8
{
	/** @brief Keep the validator's historical severity and blocking result. */
	Default,
	/** @brief Report a warning without invalidating the asset. */
	Warning,
	/** @brief Report an error and invalidate the asset. */
	Error
};

/**
 * @brief Shared ValidatorX validation policy for the current project.
 * @details Project settings are stored in DefaultGame.ini and can be version controlled.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "ValidatorX"))
class VALIDATORX_API UValidatorXProjectSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** @brief Places ValidatorX policy in Project Settings. */
	virtual FName GetContainerName() const override { return TEXT("Project"); }

	/** @brief Groups these settings with other project plugins. */
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	/** @brief Returns the project settings section identifier. */
	virtual FName GetSectionName() const override { return TEXT("ValidatorX"); }

	/** @brief Maximum counted nodes in a Blueprint graph before a violation is reported. */
	UPROPERTY(EditAnywhere, Config, Category = "Limits", meta = (ClampMin = "1", UIMin = "1"))
	int32 MaxBlueprintGraphNodes = 200;

	/** @brief Maximum texture sample expressions in a material graph before a violation is reported. */
	UPROPERTY(EditAnywhere, Config, Category = "Limits", meta = (ClampMin = "1", UIMin = "1"))
	int32 MaxMaterialTextureSamples = 16;

	/** @brief Content Browser folders excluded from all ValidatorX checks, including descendants. */
	UPROPERTY(EditAnywhere, Config, Category = "Exclusions", meta = (LongPackageName, ForceShowPluginContent))
	TArray<FDirectoryPath> IgnoredFolders;

	/** @brief Individual assets excluded from all ValidatorX checks without loading them. */
	UPROPERTY(EditAnywhere, Config, Category = "Exclusions")
	TArray<TSoftObjectPtr<UObject>> IgnoredAssets;

	/**
	 * @brief Tests whether the metadata matches an excluded folder or individual asset.
	 * @param AssetData Asset metadata; invalid metadata never matches an exclusion.
	 * @return True when the asset is explicitly excluded or belongs to an excluded folder.
	 */
	[[nodiscard]] bool IsAssetExcluded(const FAssetData& AssetData) const;

	/** @brief Per-class severity overrides; absent entries use each validator's existing behavior. */
	UPROPERTY(EditAnywhere, Config, Category = "Severity")
	TMap<TSoftClassPtr<UValidatorXBase>, EValidatorXSeverity> SeverityOverrides;

	/**
	 * @brief Resolves the project severity override without loading a validator class.
	 * @param ValidatorClass Concrete validator class.
	 * @return Configured severity or Default when no override exists.
	 */
	[[nodiscard]] EValidatorXSeverity GetValidatorSeverity(const UClass* ValidatorClass) const;
};
