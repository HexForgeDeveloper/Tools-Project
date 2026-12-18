#include "Tests/DataAssets/TestCharacterStatsDataAsset.h"


UToolsCharacterStatsDataAsset::UToolsCharacterStatsDataAsset()
{
	MaxHealth = 150.0f;
	MaxStamina = 90.0f;
	MoveSpeed = 520.0f;
	Level = 7;
	bElite = false;
	Attributes = {{TEXT("Strength"), 12}, {TEXT("Agility"), 18}, {TEXT("Intellect"), 9}};
}
