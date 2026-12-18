#include "Tests/DataAssets/TestAudioDataAsset.h"

#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"

UToolsAudioDataAsset::UToolsAudioDataAsset()
{
	Sound = {};
	Volume = 0.7f;
	PitchRange = FVector2D(0.9, 1.1);
	Attenuation = {};
	bLoop = true;
	SurfaceTypes = {TEXT("Metal"), TEXT("Stone"), TEXT("Wood")};
}
