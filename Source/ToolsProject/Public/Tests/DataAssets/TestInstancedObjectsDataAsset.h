#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestInstancedObjectsDataAsset.generated.h"

/** @brief Instances sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - InstancedObjects"))
class TOOLSPROJECT_API UToolsInstancedObjectsDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsInstancedObjectsDataAsset();

	/** @brief Owned editable modifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, Category = "Instances")
	TObjectPtr<UToolsTestDataAssetModifier> PrimaryModifier;

	/** @brief Owned editable modifier array. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, Category = "Instances")
	TArray<TObjectPtr<UToolsTestDataAssetModifier>> AdditionalModifiers;

	/** @brief Modifier profile identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instances")
	FName ProfileName;

	/** @brief Base profile multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instances", meta = (ClampMin="0"))
	float BaseMultiplier;
};
