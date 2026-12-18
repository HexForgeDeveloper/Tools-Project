#include "Tests/DataAssets/TestMovementDataAsset.h"

#include "Curves/CurveFloat.h"

UToolsMovementDataAsset::UToolsMovementDataAsset()
{
	WalkSpeed = 350.0f;
	SprintSpeed = 750.0f;
	JumpVelocity = 480.0f;
	GravityScale = 1.2f;
	AirControl = 0.35f;
	AccelerationCurve = {};
}
