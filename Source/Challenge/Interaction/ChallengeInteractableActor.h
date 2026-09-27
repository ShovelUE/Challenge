// Challenge — placeable interactable: a mesh plus a 250 cm interaction sphere.
// Parent of BP_Campfire (Day 3), BP_Checkpoint and BP_GamePassBoard (Day 6).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/ChallengeInteractable.h"
#include "ChallengeInteractableActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChallengeInteracted, AActor*, InstigatorActor);

UCLASS(Blueprintable)
class CHALLENGE_API AChallengeInteractableActor : public AActor, public IChallengeInteractable
{
	GENERATED_BODY()

public:
	AChallengeInteractableActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Overlaps pawns only; UChallengeInteractionComponent shows Prompt on overlap and DoInteract searches these overlaps. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<USphereComponent> InteractionSphere;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText Prompt;

	/** Fired after Interact; Blueprints bind here instead of overriding. */
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnChallengeInteracted OnInteracted;

	/** Day 13: the same moment as OnInteracted, as an overridable event (a parameterised dispatcher cannot be bound from MCP). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Interaction")
	void ReceiveInteracted(AActor* InstigatorActor);

	virtual void Interact_Implementation(AActor* InstigatorActor) override;
	virtual FText GetInteractPrompt_Implementation() override;
};
