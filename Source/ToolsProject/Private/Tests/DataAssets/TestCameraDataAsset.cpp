#include "Tests/DataAssets/TestCameraDataAsset.h"


UToolsCameraDataAsset::UToolsCameraDataAsset()
{
	FieldOfView = 85.0f;
	SocketOffset = FVector(0.0, 55.0, 75.0);
	RotationOffset = FRotator(-12.0, 0.0, 0.0);
	PitchLimits = FVector2D(-65.0, 50.0);
	LagSpeed = 8.0f;
	bUseCollision = true;
}
