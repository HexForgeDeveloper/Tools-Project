#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestQuestDataAsset.generated.h"

/** @brief Quest sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Quest"))
class TOOLSPROJECT_API UToolsQuestDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsQuestDataAsset();

	/** @brief Quest identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName QuestId;

	/** @brief Localized quest title. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FText Title;

	/** @brief Ordered quest objectives. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	TArray<FToolsTestQuestObjective> Objectives;

	/** @brief Gold reward. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest", meta = (ClampMin="0"))
	int32 RewardGold;

	/** @brief Optional reward assets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	TArray<TSoftObjectPtr<UDataAsset>> Rewards;

	/** @brief Whether the quest can be repeated. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	bool bRepeatable;
};
