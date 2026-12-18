#include "Tests/DataAssets/TestUIThemeDataAsset.h"

#include "Engine/Texture2D.h"

UToolsUIThemeDataAsset::UToolsUIThemeDataAsset()
{
	ThemeId = TEXT("DarkAmber");
	Palette = {{TEXT("Background"), FLinearColor(0.02f, 0.02f, 0.025f, 1.0f)}, {TEXT("Accent"), FLinearColor(1.0f, 0.5f, 0.05f, 1.0f)}};
	FontSize = 18;
	Padding = FVector2D(12.0, 8.0);
	Icon = {};
	bHighContrast = false;
}
