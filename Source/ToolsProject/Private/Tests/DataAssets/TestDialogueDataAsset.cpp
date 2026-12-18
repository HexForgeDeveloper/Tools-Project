#include "Tests/DataAssets/TestDialogueDataAsset.h"

#include "Sound/SoundBase.h"

UToolsDialogueDataAsset::UToolsDialogueDataAsset()
{
	Speaker = TEXT("Quartermaster");
	Lines = {FText::FromString(TEXT("Welcome back.")), FText::FromString(TEXT("Your supplies are ready.")), FText::FromString(TEXT("Stay safe out there."))};
	Voice = {};
	NextDialogue = {};
	bSkippable = true;
}
