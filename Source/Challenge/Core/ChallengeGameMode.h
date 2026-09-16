// Challenge — game mode. Honours the console variable `challenge.StartTag` so every session
// (and every smoke test) can enter PIE at a named PlayerStart. Day 6: owns the active checkpoint
// (persisted through UChallengeSaveSubsystem, restored in InitGame) and respawns dead players there.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ChallengeGameMode.generated.h"

class APlayerStart;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChallengeCheckpointChanged, FName, CheckpointTag);

UCLASS()
class CHALLENGE_API AChallengeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AChallengeGameMode();

	/** Current value of `challenge.StartTag` (trimmed; empty = engine default selection). */
	UFUNCTION(BlueprintPure, Category = "Challenge|Spawn")
	static FString GetRequestedStartTag();

	/** Makes CheckpointTag the respawn point and persists it; Activator's health is stored when it is a ChallengeCharacterBase. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Checkpoints")
	void SetActiveCheckpoint(FName CheckpointTag, AActor* Activator = nullptr);

	/** Destroys Controller's pawn and restarts it at the active checkpoint (else the requested / default start). */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Checkpoints")
	bool RespawnPlayer(AController* Controller);

	UFUNCTION(BlueprintPure, Category = "Challenge|Checkpoints")
	FName GetActiveCheckpointTag() const { return ActiveCheckpointTag; }

	UPROPERTY(BlueprintAssignable, Category = "Challenge|Checkpoints")
	FOnChallengeCheckpointChanged OnCheckpointChanged;

	/** Restore the saved checkpoint in InitGame so the first spawn honours it (`challenge.StartTag` still wins). */
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|Checkpoints")
	bool bLoadCheckpointOnStart = true;

	/** Tag of the PlayerStart the player respawns at; None until a checkpoint was activated or loaded. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Challenge|Checkpoints")
	FName ActiveCheckpointTag;

	/** Number of RespawnPlayer calls that produced a pawn this session. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Challenge|Checkpoints")
	int32 RespawnCount = 0;

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

private:
	APlayerStart* FindPlayerStartByTag(FName Tag) const;
};
