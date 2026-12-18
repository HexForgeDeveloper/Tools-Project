#include "Tests/DataAssets/TestLootTableDataAsset.h"


UToolsLootTableDataAsset::UToolsLootTableDataAsset()
{
	Entries = {};
	RollCount = 3;
	DropChance = 0.75f;
	bAllowDuplicates = false;
	RandomSeed = 1701;
	Entries.AddDefaulted();
	Entries[0].Weight = 0.7f;
	Entries.AddDefaulted();
	Entries[1].MinCount = 2;
	Entries[1].MaxCount = 5;
	Entries[1].Weight = 0.3f;
}
