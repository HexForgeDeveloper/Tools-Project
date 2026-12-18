#include "Tests/DataAssets/TestVisualEffectDataAsset.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

UToolsVisualEffectDataAsset::UToolsVisualEffectDataAsset()
{
	Tint = FLinearColor(1.0f, 0.2f, 0.05f, 1.0f);
	AttachmentTransform = FTransform(FRotator(0.0, 45.0, 0.0), FVector(0.0, 0.0, 80.0), FVector(1.5));
	Intensity = 8.0f;
	Lifetime = 2.25f;
	Mesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
	Material = {};
}
