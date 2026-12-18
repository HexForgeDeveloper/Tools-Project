#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestVisualEffectDataAsset.generated.h"

class UStaticMesh;
class UMaterialInterface;

/** @brief VFX sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - VisualEffect"))
class TOOLSPROJECT_API UToolsVisualEffectDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsVisualEffectDataAsset();

	/** @brief Effect tint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	FLinearColor Tint;

	/** @brief Local attachment transform. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	FTransform AttachmentTransform;

	/** @brief Visual intensity multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX", meta = (ClampMin="0"))
	float Intensity;

	/** @brief Lifetime in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX", meta = (ClampMin="0"))
	float Lifetime;

	/** @brief Optional visual mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** @brief Optional visual material. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	TSoftObjectPtr<UMaterialInterface> Material;
};
