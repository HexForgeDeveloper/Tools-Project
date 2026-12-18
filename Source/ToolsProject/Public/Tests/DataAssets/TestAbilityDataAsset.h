#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestAbilityDataAsset.generated.h"

class UAnimMontage;

/** @brief Ability sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Ability"))
class TOOLSPROJECT_API UToolsAbilityDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsAbilityDataAsset();

	/** @brief Ability identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ability")
	FName AbilityId;

	/** @brief Resource cost. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ability", meta = (ClampMin="0"))
	double EnergyCost;

	/** @brief Cooldown in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ability", meta = (ClampMin="0"))
	float Cooldown;

	/** @brief Effect color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ability")
	FLinearColor EffectColor;

	/** @brief Unique ability tags. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ability")
	TSet<FName> Tags;

	/** @brief Optional casting animation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ability")
	TSoftObjectPtr<UAnimMontage> CastAnimation;
};
