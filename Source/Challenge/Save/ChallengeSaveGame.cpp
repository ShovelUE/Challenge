#include "Save/ChallengeSaveGame.h"

#include "Challenge.h"

void UChallengeSaveGame::ResetToDefault()
{
	CheckpointTag = NAME_None;
	Health = 100.f;
	DayStatus.Reset();
	SavedAt = FDateTime();
	SaveVersion = LatestSaveVersion;

	UE_LOG(LogChallenge, Log, TEXT("Save data reset to defaults"));
}
