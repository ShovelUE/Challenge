// Challenge — game mode. Honours the console variable `challenge.StartTag` so every session
// (and every smoke test) can enter PIE at a named PlayerStart.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ChallengeGameMode.generated.h"

UCLASS()
class CHALLENGE_API AChallengeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AChallengeGameMode();

	/** Current value of `challenge.StartTag` (trimmed; empty = engine default selection). */
	UFUNCTION(BlueprintPure, Category = "Challenge|Spawn")
	static FString GetRequestedStartTag();

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	// ToDo Day 6: SetActiveCheckpoint(FName) / RespawnPlayer(AController*) for checkpoints and death respawn.
};
