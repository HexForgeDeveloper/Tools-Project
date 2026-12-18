#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tests/DataAssets/TestDataAssetTypes.h"
#include "TestUIThemeDataAsset.generated.h"

class UTexture2D;

/** @brief UI sample schema for manual Data Asset editor checks; not an automation test. */
UCLASS(BlueprintType, meta = (DisplayName = "Test Data Asset - UITheme"))
class TOOLSPROJECT_API UToolsUIThemeDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes representative editable values without loading optional assets. */
	UToolsUIThemeDataAsset();

	/** @brief Theme identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	FName ThemeId;

	/** @brief Named interface colors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TMap<FName, FLinearColor> Palette;

	/** @brief Default font size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin="6", ClampMax="72"))
	int32 FontSize;

	/** @brief Horizontal and vertical padding. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	FVector2D Padding;

	/** @brief Optional theme icon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TSoftObjectPtr<UTexture2D> Icon;

	/** @brief Whether high contrast is enabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	bool bHighContrast;
};
