// Challenge — checkpoint (Day 6): an interactable post with a beacon light. Resting here (E) makes it the active
// checkpoint on AChallengeGameMode, which persists it through UChallengeSaveSubsystem; death respawns there.
// CheckpointTag must equal the PlayerStartTag of the PlayerStart the player respawns at (Ford / EnemyCamp / Cave).

#pragma once

#include "CoreMinimal.h"
#include "Interaction/ChallengeInteractableActor.h"
#include "ChallengeCheckpoint.generated.h"

class UPointLightComponent;

UCLASS(Blueprintable)
class CHALLENGE_API AChallengeCheckpoint : public AChallengeInteractableActor
{
	GENERATED_BODY()

public:
	AChallengeCheckpoint();

	/** Tag of the PlayerStart the player respawns at after resting here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Checkpoint")
	FName CheckpointTag;

	UFUNCTION(BlueprintPure, Category = "Checkpoint")
	bool IsActiveCheckpoint() const { return bActive; }

	virtual void Interact_Implementation(AActor* InstigatorActor) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Beacon above the post: dim blue while idle, warm orange while this is the active checkpoint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Checkpoint")
	TObjectPtr<UPointLightComponent> Beacon;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Checkpoint")
	bool bActive = false;

	UPROPERTY(EditDefaultsOnly, Category = "Checkpoint")
	FLinearColor IdleColor = FLinearColor(0.2f, 0.5f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Checkpoint")
	FLinearColor ActiveColor = FLinearColor(1.f, 0.55f, 0.2f);

	UPROPERTY(EditDefaultsOnly, Category = "Checkpoint")
	float IdleIntensity = 600.f;

	UPROPERTY(EditDefaultsOnly, Category = "Checkpoint")
	float ActiveIntensity = 3000.f;

private:
	UFUNCTION()
	void HandleCheckpointChanged(FName NewCheckpointTag);

	void ApplyBeaconState();
};
