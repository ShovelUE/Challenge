#include "Save/ChallengeSaveSubsystem.h"

#include "Challenge.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Save/ChallengeSaveGame.h"

const FString UChallengeSaveSubsystem::SlotName(TEXT("ChallengeSlot"));

namespace
{
	void ResetSave(const TArray<FString>& Args)
	{
		const bool bDeleted = UGameplayStatics::DeleteGameInSlot(UChallengeSaveSubsystem::SlotName, UChallengeSaveSubsystem::UserIndex);
		UE_LOG(LogChallenge, Log, TEXT("Challenge.ResetSave: slot %s %s"), *UChallengeSaveSubsystem::SlotName, bDeleted ? TEXT("deleted") : TEXT("did not exist"));
	}

	FAutoConsoleCommand ChallengeResetSave(
		TEXT("Challenge.ResetSave"),
		TEXT("Deletes the Challenge save slot so the next PIE starts without an active checkpoint."),
		FConsoleCommandWithArgsDelegate::CreateStatic(&ResetSave));
}

bool UChallengeSaveSubsystem::SaveCheckpoint(FName CheckpointTag, float Health)
{
	if (!Current)
	{
		Current = Cast<UChallengeSaveGame>(UGameplayStatics::CreateSaveGameObject(UChallengeSaveGame::StaticClass()));
	}
	if (!Current)
	{
		UE_LOG(LogChallenge, Warning, TEXT("SaveCheckpoint: could not create a UChallengeSaveGame"));
		return false;
	}

	Current->CheckpointTag = CheckpointTag;
	Current->Health = Health;
	Current->SavedAt = FDateTime::UtcNow();
	Current->SaveVersion = UChallengeSaveGame::LatestSaveVersion;

	const bool bSaved = UGameplayStatics::SaveGameToSlot(Current, SlotName, UserIndex);
	if (bSaved)
	{
		UE_LOG(LogChallenge, Log, TEXT("Checkpoint saved: %s (health %.0f) -> slot %s"), *CheckpointTag.ToString(), Health, *SlotName);
		OnSaveChanged.Broadcast(CheckpointTag);
	}
	else
	{
		UE_LOG(LogChallenge, Warning, TEXT("Checkpoint %s could not be written to slot %s"), *CheckpointTag.ToString(), *SlotName);
	}
	return bSaved;
}

UChallengeSaveGame* UChallengeSaveSubsystem::LoadLatest()
{
	if (!UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex))
	{
		Current = nullptr;
		UE_LOG(LogChallenge, Log, TEXT("No save in slot %s"), *SlotName);
		return nullptr;
	}

	Current = Cast<UChallengeSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));
	if (Current)
	{
		UE_LOG(LogChallenge, Log, TEXT("Save loaded: checkpoint %s (health %.0f, saved %s, version %d)"),
			*Current->CheckpointTag.ToString(), Current->Health, *Current->SavedAt.ToString(), Current->SaveVersion);
	}
	else
	{
		UE_LOG(LogChallenge, Warning, TEXT("Slot %s exists but is not a UChallengeSaveGame"), *SlotName);
	}
	return Current;
}

bool UChallengeSaveSubsystem::HasSave() const
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex);
}

bool UChallengeSaveSubsystem::DeleteSave()
{
	Current = nullptr;
	const bool bDeleted = UGameplayStatics::DeleteGameInSlot(SlotName, UserIndex);
	UE_LOG(LogChallenge, Log, TEXT("Save slot %s %s"), *SlotName, bDeleted ? TEXT("deleted") : TEXT("did not exist"));
	OnSaveChanged.Broadcast(NAME_None);
	return bDeleted;
}
