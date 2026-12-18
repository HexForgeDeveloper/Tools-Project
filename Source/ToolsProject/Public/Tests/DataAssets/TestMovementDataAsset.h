#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestMovementDataAsset.generated.h"

class UCurveFloat;

/** @brief Movement sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Movement"))
class TOOLSPROJECT_API UToolsMovementDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsMovementDataAsset();

	/** @brief Walking speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin="0"))
	float WalkSpeed;

	/** @brief Sprinting speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin="0"))
	float SprintSpeed;

	/** @brief Vertical jump velocity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float JumpVelocity;

	/** @brief Gravity multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin="0"))
	float GravityScale;

	/** @brief Air control fraction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin="0", ClampMax="1"))
	float AirControl;

	/** @brief Optional acceleration curve. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	TSoftObjectPtr<UCurveFloat> AccelerationCurve;
};
