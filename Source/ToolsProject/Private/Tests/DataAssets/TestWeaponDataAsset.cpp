#include "Tests/DataAssets/TestWeaponDataAsset.h"

#include "Curves/CurveFloat.h"
#include "GameFramework/Actor.h"

UToolsWeaponDataAsset::UToolsWeaponDataAsset()
{
	Damage = 28.5f;
	FireRate = 4.0f;
	MagazineSize = 24;
	AmmoType = TEXT("Rifle");
	Recoil = FVector(1.2, 0.3, 0.0);
	DamageFalloff = {1.0f, 0.85f, 0.55f, 0.2f};
	DamageCurve = {};
	ProjectileClass = AActor::StaticClass();
}
