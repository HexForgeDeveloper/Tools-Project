#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestAIDataAsset.generated.h"

/** @brief AI sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - AI"))
class TOOLSPROJECT_API UToolsAIDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsAIDataAsset();

	/** @brief Default aggression policy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	EToolsTestAggression Aggression;

	/** @brief Detection radius in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI", meta = (ClampMin="0"))
	float DetectionRadius;

	/** @brief Reaction delay in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI", meta = (ClampMin="0"))
	float ReactionTime;

	/** @brief Local patrol points. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	TArray<FVector> PatrolPoints;

	/** @brief Unique hostile factions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	TSet<FName> HostileFactions;
};
