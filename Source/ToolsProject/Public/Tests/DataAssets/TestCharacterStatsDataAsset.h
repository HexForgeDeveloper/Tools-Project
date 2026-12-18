#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestCharacterStatsDataAsset.generated.h"

/** @brief Stats sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - CharacterStats"))
class TOOLSPROJECT_API UToolsCharacterStatsDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsCharacterStatsDataAsset();

	/** @brief Maximum health. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin="1"))
	float MaxHealth;

	/** @brief Maximum stamina. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin="0"))
	float MaxStamina;

	/** @brief Movement speed in centimeters per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin="0"))
	float MoveSpeed;

	/** @brief Character level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin="1"))
	int32 Level;

	/** @brief Whether elite bonuses apply. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	bool bElite;

	/** @brief Named character attributes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	TMap<FName, int32> Attributes;
};
