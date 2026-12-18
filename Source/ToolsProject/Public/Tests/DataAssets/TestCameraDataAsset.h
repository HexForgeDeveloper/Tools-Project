#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestCameraDataAsset.generated.h"

/** @brief Camera sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Camera"))
class TOOLSPROJECT_API UToolsCameraDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsCameraDataAsset();

	/** @brief Horizontal field of view. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin="5", ClampMax="170"))
	float FieldOfView;

	/** @brief Camera socket offset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	FVector SocketOffset;

	/** @brief Camera rotation offset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	FRotator RotationOffset;

	/** @brief Allowed camera pitch interval. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	FVector2D PitchLimits;

	/** @brief Camera lag interpolation speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin="0"))
	float LagSpeed;

	/** @brief Whether camera collision is enabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	bool bUseCollision;
};
