// Challenge — save subsystem (Day 6). Scaffolded by ui.scaffold_save_subsystem and normalised: the async
// SaveAsync / LoadAsync pair on "SaveSlot_%d" (LogTemp) became synchronous SaveCheckpoint / LoadLatest on one named
// slot so the game mode can read the checkpoint during InitGame; DeleteSave and the Challenge.ResetSave console
// command were added so smokes start deterministic; OnSaveComplete / OnLoadComplete became OnSaveChanged.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ChallengeSaveSubsystem.generated.h"

class UChallengeSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChallengeSaveChanged, FName, CheckpointTag);

UCLASS()
class CHALLENGE_API UChallengeSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static const FString SlotName;
	static constexpr int32 UserIndex = 0;

	/** Persists CheckpointTag + Health into the slot and broadcasts OnSaveChanged. */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool SaveCheckpoint(FName CheckpointTag, float Health);

	/** Loads the slot (null when none exists) and caches it as the current save. */
	UFUNCTION(BlueprintCallable, Category = "Save")
	UChallengeSaveGame* LoadLatest();

	UFUNCTION(BlueprintPure, Category = "Save")
	bool HasSave() const;

	/** Deletes the slot and forgets the current save (also reachable as the console command Challenge.ResetSave). */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool DeleteSave();

	UFUNCTION(BlueprintPure, Category = "Save")
	UChallengeSaveGame* GetCurrent() const { return Current; }

	UPROPERTY(BlueprintAssignable, Category = "Save")
	FOnChallengeSaveChanged OnSaveChanged;

private:
	UPROPERTY(Transient)
	TObjectPtr<UChallengeSaveGame> Current;
};
