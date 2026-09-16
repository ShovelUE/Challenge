// Challenge — the Game Pass board sign at the camp (Day 6): interacting opens / closes the in-game board
// (AChallengePlayerController::ToggleGamePassBoard), the same widget Tab toggles.

#pragma once

#include "CoreMinimal.h"
#include "Interaction/ChallengeInteractableActor.h"
#include "ChallengeGamePassBoardActor.generated.h"

UCLASS(Blueprintable)
class CHALLENGE_API AChallengeGamePassBoardActor : public AChallengeInteractableActor
{
	GENERATED_BODY()

public:
	AChallengeGamePassBoardActor();

	virtual void Interact_Implementation(AActor* InstigatorActor) override;
};
