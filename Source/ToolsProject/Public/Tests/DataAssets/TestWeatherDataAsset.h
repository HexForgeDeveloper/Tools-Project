#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestWeatherDataAsset.generated.h"

/** @brief Weather sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Weather"))
class TOOLSPROJECT_API UToolsWeatherDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsWeatherDataAsset();

	/** @brief Weather preset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather")
	EToolsTestWeather Weather;

	/** @brief Sky tint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather")
	FLinearColor SkyTint;

	/** @brief World-space wind velocity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather")
	FVector Wind;

	/** @brief Weather intensity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather", meta = (ClampMin="0", ClampMax="1"))
	float Intensity;

	/** @brief Preset transition time. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather", meta = (ClampMin="0"))
	float TransitionTime;
};
