#include "Tests/DataAssets/TestObjectReferencesDataAsset.h"

#include "GameFramework/Actor.h"
#include "Engine/StaticMesh.h"

UToolsObjectReferencesDataAsset::UToolsObjectReferencesDataAsset()
{
	DirectReference = nullptr;
	SoftReference = {};
	ReferenceList = {};
	ActorClass = AActor::StaticClass();
	SoftActorClass = TSoftClassPtr<AActor>(FSoftObjectPath(TEXT("/Script/Engine.Actor")));
	PreviewMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cube.Cube")));
}
