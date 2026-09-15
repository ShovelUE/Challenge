#include "Core/ChallengeGameMode.h"

#include "Challenge.h"
#include "Characters/ChallengePlayerCharacter.h"
#include "Core/ChallengePlayerController.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"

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

AActor* AChallengeGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const FString RequestedTag = GetRequestedStartTag();
	if (!RequestedTag.IsEmpty())
	{
		const FName TagName(*RequestedTag);
		for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
		{
			if (It->PlayerStartTag == TagName)
			{
				UE_LOG(LogChallenge, Log, TEXT("challenge.StartTag=%s -> spawning at %s"), *RequestedTag, *It->GetName());
				return *It;
			}
		}
		UE_LOG(LogChallenge, Warning, TEXT("challenge.StartTag=%s matched no PlayerStart; using default selection"), *RequestedTag);
	}

	return Super::ChoosePlayerStart_Implementation(Player);
}
