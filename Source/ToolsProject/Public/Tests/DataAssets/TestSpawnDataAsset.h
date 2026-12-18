#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestSpawnDataAsset.generated.h"

class AActor;

/** @brief Spawn sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Spawn"))
class TOOLSPROJECT_API UToolsSpawnDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsSpawnDataAsset();

	/** @brief Allowed actor classes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TArray<TSubclassOf<AActor>> ActorTypes;

	/** @brief Time between spawns. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin="0.1"))
	float SpawnInterval;

	/** @brief Maximum live actors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin="1"))
	int32 MaxAlive;

	/** @brief Local spawn bounds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	FBox SpawnBounds;

	/** @brief Deterministic spawn seed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	int32 Seed;

	/** @brief Whether this spawn configuration is enabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bEnabled;
};
