#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestAudioDataAsset.generated.h"

class USoundBase;
class USoundAttenuation;

/** @brief Audio sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Audio"))
class TOOLSPROJECT_API UToolsAudioDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsAudioDataAsset();

	/** @brief Optional sound asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TSoftObjectPtr<USoundBase> Sound;

	/** @brief Playback volume multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin="0", ClampMax="2"))
	float Volume;

	/** @brief Minimum and maximum randomized pitch. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	FVector2D PitchRange;

	/** @brief Optional attenuation settings. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TSoftObjectPtr<USoundAttenuation> Attenuation;

	/** @brief Whether the sound should loop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	bool bLoop;

	/** @brief Surface categories used by this sound. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TArray<FName> SurfaceTypes;
};
