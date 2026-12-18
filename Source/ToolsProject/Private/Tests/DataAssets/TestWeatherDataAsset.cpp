#include "Tests/DataAssets/TestWeatherDataAsset.h"


UToolsWeatherDataAsset::UToolsWeatherDataAsset()
{
	Weather = EToolsTestWeather::Rain;
	SkyTint = FLinearColor(0.25f, 0.3f, 0.4f, 1.0f);
	Wind = FVector(250.0, 100.0, 0.0);
	Intensity = 0.65f;
	TransitionTime = 12.0f;
}
