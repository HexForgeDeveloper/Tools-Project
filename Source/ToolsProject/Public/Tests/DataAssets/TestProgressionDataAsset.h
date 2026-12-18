#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestProgressionDataAsset.generated.h"

class UCurveFloat;

/** @brief Progression sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Progression"))
class TOOLSPROJECT_API UToolsProgressionDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsProgressionDataAsset();

	/** @brief Maximum character level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression", meta = (ClampMin="1"))
	int32 MaxLevel;

	/** @brief Experience thresholds by level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	TArray<int32> ExperienceByLevel;

	/** @brief Damage scaling checkpoints. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	TMap<int32, float> DamageScaleByLevel;

	/** @brief Optional progression curve. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	TSoftObjectPtr<UCurveFloat> ExperienceCurve;

	/** @brief Lifetime experience cap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression", meta = (ClampMin="0"))
	int64 LifetimeExperienceCap;
};
