#include "Tests/DataAssets/TestQuestDataAsset.h"


UToolsQuestDataAsset::UToolsQuestDataAsset()
{
	QuestId = TEXT("FindLostRelic");
	Title = FText::FromString(TEXT("The Lost Relic"));
	Objectives = {};
	RewardGold = 250;
	Rewards = {};
	bRepeatable = false;
	Objectives.AddDefaulted();
	Objectives.AddDefaulted();
	Objectives[1].ObjectiveId = TEXT("CollectRelic");
	Objectives[1].Description = FText::FromString(TEXT("Collect three relic fragments."));
	Objectives[1].TargetCount = 3;
}
