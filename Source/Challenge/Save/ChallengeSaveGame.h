// Challenge — the save slot (Day 6). Scaffolded by ui.scaffold_save_game and normalised: the base class changed from
// ULocalPlayerSaveGame (its slot API needs a ULocalPlayer) to USaveGame so AChallengeGameMode::InitGame can load it
// synchronously through UGameplayStatics; LogTemp -> LogChallenge; the HandlePostLoad migration stub became a plain
// SaveVersion field; SavedAt added. Written and read only by UChallengeSaveSubsystem.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ChallengeSaveGame.generated.h"

UCLASS()
class CHALLENGE_API UChallengeSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 LatestSaveVersion = 1;

	/** Tag of the active checkpoint (a PlayerStartTag); None = the player never rested. */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "SaveData")
	FName CheckpointTag;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "SaveData")
	float Health = 100.f;

	/** One EChallengeDayStatus per calendar day (index 0 = Day 1). */
	// Written by the challenge_gamepass_set_status toolset alongside DT_GamePass (Day 10, Content/Python/ShovelToolsets/).
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "SaveData")
	TArray<uint8> DayStatus;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "SaveData")
	FDateTime SavedAt;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "SaveData")
	int32 SaveVersion = LatestSaveVersion;

	UFUNCTION(BlueprintCallable, Category = "Save")
	void ResetToDefault();
};
