// Challenge — interface for anything the player can use with the Interact action (E).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ChallengeInteractable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UChallengeInteractable : public UInterface
{
	GENERATED_BODY()
};

class CHALLENGE_API IChallengeInteractable
{
	GENERATED_BODY()

public:
	/** Perform the interaction. InstigatorActor is the pawn that pressed Interact. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Challenge|Interaction")
	void Interact(AActor* InstigatorActor);

	/** Text shown by the interaction prompt (Day 5). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Challenge|Interaction")
	FText GetInteractPrompt();
};
