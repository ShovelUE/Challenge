// Challenge — native base of WBP_Prompt (Day 5): one TextBlock that UChallengeInteractionComponent drives.
// UChallengeHUDWidget (Day 6) lives beside it in UI/.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChallengePromptWidget.generated.h"

class UTextBlock;

UCLASS()
class CHALLENGE_API UChallengePromptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Sets the prompt line; the TextBlock shows it as "[E] <InText>". */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Interaction")
	void SetPromptText(const FText& InText);

	UFUNCTION(BlueprintPure, Category = "Challenge|Interaction")
	FText GetPromptText() const { return CurrentText; }

	/** How often SetPromptText ran on this instance (smoke / debug aid). */
	UFUNCTION(BlueprintPure, Category = "Challenge|Interaction")
	int32 GetUpdateCount() const { return UpdateCount; }

protected:
	/** Bound by name in WBP_Prompt; optional so a bare child without the TextBlock still compiles. */
	UPROPERTY(BlueprintReadOnly, Category = "Challenge|Interaction", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PromptText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Challenge|Interaction")
	FText CurrentText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Challenge|Interaction")
	int32 UpdateCount = 0;
};
