#include "Tests/DataAssets/TestSpawnDataAsset.h"

#include "GameFramework/Actor.h"

UToolsSpawnDataAsset::UToolsSpawnDataAsset()
{
	ActorTypes = {AActor::StaticClass()};
	SpawnInterval = 3.0f;
	MaxAlive = 6;
	SpawnBounds = FBox(FVector(-500.0, -500.0, 0.0), FVector(500.0, 500.0, 250.0));
	Seed = 90210;
	bEnabled = true;
}
