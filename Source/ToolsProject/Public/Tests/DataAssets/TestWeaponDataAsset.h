#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestWeaponDataAsset.generated.h"

class UCurveFloat;
class AActor;

/** @brief Weapon sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - Weapon"))
class TOOLSPROJECT_API UToolsWeaponDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsWeaponDataAsset();

	/** @brief Damage dealt by one hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin="0"))
	float Damage;

	/** @brief Shots per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin="0.01"))
	float FireRate;

	/** @brief Rounds in one magazine. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin="1"))
	int32 MagazineSize;

	/** @brief Required ammunition category. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	FName AmmoType;

	/** @brief Recoil rotation sample. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	FVector Recoil;

	/** @brief Damage multipliers by distance band. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TArray<float> DamageFalloff;

	/** @brief Optional damage curve. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSoftObjectPtr<UCurveFloat> DamageCurve;

	/** @brief Projectile actor type. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSubclassOf<AActor> ProjectileClass;
};
