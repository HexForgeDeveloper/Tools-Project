#include "Tests/DataAssets/TestAIDataAsset.h"


UToolsAIDataAsset::UToolsAIDataAsset()
{
	Aggression = EToolsTestAggression::Defensive;
	DetectionRadius = 1800.0f;
	ReactionTime = 0.4f;
	PatrolPoints = {FVector(0.0, 0.0, 0.0), FVector(500.0, 0.0, 0.0), FVector(500.0, 400.0, 0.0)};
	HostileFactions = {TEXT("Bandits"), TEXT("Monsters")};
}
