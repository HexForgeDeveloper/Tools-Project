#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestArmorDataAsset.generated.h"

/** @brief Armor sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Armor"))
class TOOLSPROJECT_API UToolsArmorDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsArmorDataAsset();

	/** @brief Equipped body slot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	EToolsTestEquipmentSlot Slot;

	/** @brief Flat defense value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor", meta = (ClampMin="0"))
	int32 Defense;

	/** @brief Resistance by damage type. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	TMap<FName, float> Resistances;

	/** @brief Whether this armor uses heavy movement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	bool bHeavy;

	/** @brief Armor color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	FLinearColor Tint;
};
