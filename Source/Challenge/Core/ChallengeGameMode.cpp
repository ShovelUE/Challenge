#include "Core/ChallengeGameMode.h"

#include "Challenge.h"
#include "Characters/ChallengeCharacterBase.h"
#include "Characters/ChallengePlayerCharacter.h"
#include "Core/ChallengePlayerController.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"
#include "Save/ChallengeSaveGame.h"
#include "Save/ChallengeSaveSubsystem.h"

namespace
{
	TAutoConsoleVariable<FString> CVarChallengeStartTag(
		TEXT("challenge.StartTag"),
		TEXT(""),
		TEXT("When non-empty, AChallengeGameMode spawns players at the PlayerStart whose PlayerStartTag equals this value."),
		ECVF_Default);
}

AChallengeGameMode::AChallengeGameMode()
{
	DefaultPawnClass = AChallengePlayerCharacter::StaticClass();
	PlayerControllerClass = AChallengePlayerController::StaticClass();
}

FString AChallengeGameMode::GetRequestedStartTag()
{
	return CVarChallengeStartTag.GetValueOnGameThread().TrimStartAndEnd();
}

void AChallengeGameMode::SetActiveCheckpoint(FName CheckpointTag, AActor* Activator)
{
	if (CheckpointTag.IsNone())
	{
		UE_LOG(LogChallenge, Warning, TEXT("SetActiveCheckpoint: empty tag ignored (activator %s)"), *GetNameSafe(Activator));
		return;
	}

	ActiveCheckpointTag = CheckpointTag;
	UE_LOG(LogChallenge, Log, TEXT("Active checkpoint: %s"), *CheckpointTag.ToString());

	float Health = 100.f;
	if (const AChallengeCharacterBase* Character = Cast<AChallengeCharacterBase>(Activator))
	{
		Health = Character->GetHealth();
	}

	UGameInstance* GameInstance = GetGameInstance();
	if (UChallengeSaveSubsystem* Save = GameInstance ? GameInstance->GetSubsystem<UChallengeSaveSubsystem>() : nullptr)
	{
		Save->SaveCheckpoint(CheckpointTag, Health);
	}
	else
	{
		UE_LOG(LogChallenge, Warning, TEXT("SetActiveCheckpoint: no UChallengeSaveSubsystem; checkpoint %s is not persisted"), *CheckpointTag.ToString());
	}

	OnCheckpointChanged.Broadcast(CheckpointTag);
}

bool AChallengeGameMode::RespawnPlayer(AController* Controller)
{
	if (!Controller)
	{
		return false;
	}

	AActor* Start = FindPlayerStartByTag(ActiveCheckpointTag);
	if (!Start)
	{
		Start = ChoosePlayerStart(Controller);
	}
	if (!Start)
	{
		UE_LOG(LogChallenge, Warning, TEXT("RespawnPlayer: no PlayerStart for %s (checkpoint %s)"), *Controller->GetName(), *ActiveCheckpointTag.ToString());
		return false;
	}

	if (APawn* OldPawn = Controller->GetPawn())
	{
		Controller->UnPossess();
		OldPawn->Destroy();
	}

	RestartPlayerAtPlayerStart(Controller, Start);

	APawn* NewPawn = Controller->GetPawn();
	if (!NewPawn)
	{
		UE_LOG(LogChallenge, Warning, TEXT("RespawnPlayer: restart at %s produced no pawn for %s"), *Start->GetName(), *Controller->GetName());
		return false;
	}

	++RespawnCount;
	UE_LOG(LogChallenge, Log, TEXT("Respawned %s at %s (checkpoint %s), respawn #%d"), *NewPawn->GetName(), *Start->GetName(), *ActiveCheckpointTag.ToString(), RespawnCount);
	return true;
}

void AChallengeGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	if (!bLoadCheckpointOnStart)
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UChallengeSaveSubsystem* Save = GameInstance ? GameInstance->GetSubsystem<UChallengeSaveSubsystem>() : nullptr;
	const UChallengeSaveGame* Data = Save ? Save->LoadLatest() : nullptr;
	if (Data && !Data->CheckpointTag.IsNone())
	{
		ActiveCheckpointTag = Data->CheckpointTag;
		UE_LOG(LogChallenge, Log, TEXT("Active checkpoint restored from save: %s"), *ActiveCheckpointTag.ToString());
	}
}

AActor* AChallengeGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const FString RequestedTag = GetRequestedStartTag();
	if (!RequestedTag.IsEmpty())
	{
		if (APlayerStart* Start = FindPlayerStartByTag(FName(*RequestedTag)))
		{
			UE_LOG(LogChallenge, Log, TEXT("challenge.StartTag=%s -> spawning at %s"), *RequestedTag, *Start->GetName());
			return Start;
		}
		UE_LOG(LogChallenge, Warning, TEXT("challenge.StartTag=%s matched no PlayerStart; using the checkpoint / default selection"), *RequestedTag);
	}

	if (!ActiveCheckpointTag.IsNone())
	{
		if (APlayerStart* Start = FindPlayerStartByTag(ActiveCheckpointTag))
		{
			UE_LOG(LogChallenge, Log, TEXT("Active checkpoint %s -> spawning at %s"), *ActiveCheckpointTag.ToString(), *Start->GetName());
			return Start;
		}
		UE_LOG(LogChallenge, Warning, TEXT("Active checkpoint %s matched no PlayerStart; using default selection"), *ActiveCheckpointTag.ToString());
	}

	return Super::ChoosePlayerStart_Implementation(Player);
}

APlayerStart* AChallengeGameMode::FindPlayerStartByTag(FName Tag) const
{
	if (Tag.IsNone())
	{
		return nullptr;
	}

	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag == Tag)
		{
			return *It;
		}
	}
	return nullptr;
}
