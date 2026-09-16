// Challenge — the player's interaction prompt (Day 5). Listens to the owner's actor overlaps, remembers the
// focused ChallengeInteractable and shows / hides the prompt widget. Sits on AChallengePlayerCharacter.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ChallengeInteractionComponent.generated.h"

class UChallengePromptWidget;

UCLASS(ClassGroup = (Challenge), meta = (BlueprintSpawnableComponent))
class CHALLENGE_API UChallengeInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UChallengeInteractionComponent();

	/** Shows InPrompt in the prompt widget and marks the prompt visible. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	void ShowPrompt(const FText& InPrompt);

	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	void HidePrompt();

	/** The interactable the owner currently overlaps (null when none). */
	UFUNCTION(BlueprintPure, Category = "Challenge|Interaction")
	AActor* GetFocusedInteractable() const;

	/** Widget class for the prompt; WBP_Prompt once it exists. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
	TSubclassOf<UChallengePromptWidget> PromptWidgetClass;

	/** Viewport z-order of the prompt (the HUD is added at 0). */
	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	int32 PromptZOrder = 5;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Interaction")
	bool bPromptVisible = false;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Interaction")
	FText CurrentPrompt;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(Transient)
	TObjectPtr<UChallengePromptWidget> PromptWidget;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> FocusedInteractable;

private:
	UFUNCTION()
	void HandleOwnerBeginOverlap(AActor* OverlappedActor, AActor* OtherActor);

	UFUNCTION()
	void HandleOwnerEndOverlap(AActor* OverlappedActor, AActor* OtherActor);

	void EnsurePromptWidget();
};
