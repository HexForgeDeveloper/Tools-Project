#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestObjectReferencesDataAsset.generated.h"

class AActor;
class UStaticMesh;

/** @brief References sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - ObjectReferences"))
class TOOLSPROJECT_API UToolsObjectReferencesDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsObjectReferencesDataAsset();

	/** @brief Direct reference to another sample asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	TObjectPtr<UDataAsset> DirectReference;

	/** @brief Soft reference to another sample asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	TSoftObjectPtr<UDataAsset> SoftReference;

	/** @brief List of sample asset references. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	TArray<TSoftObjectPtr<UDataAsset>> ReferenceList;

	/** @brief Hard actor class reference. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	TSubclassOf<AActor> ActorClass;

	/** @brief Soft actor class reference. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	TSoftClassPtr<AActor> SoftActorClass;

	/** @brief Engine mesh reference for navigation checks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	TSoftObjectPtr<UStaticMesh> PreviewMesh;
};
