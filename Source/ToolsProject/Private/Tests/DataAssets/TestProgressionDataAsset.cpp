#include "Tests/DataAssets/TestProgressionDataAsset.h"

#include "Curves/CurveFloat.h"

UToolsProgressionDataAsset::UToolsProgressionDataAsset()
{
	MaxLevel = 8;
	ExperienceByLevel = {0, 100, 250, 500, 900, 1500, 2300, 3400};
	DamageScaleByLevel = {{1, 1.0f}, {4, 1.35f}, {8, 1.9f}};
	ExperienceCurve = {};
	LifetimeExperienceCap = 10000000000LL;
}
