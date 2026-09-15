// Challenge — player controller: registers Enhanced Input mapping contexts and owns the HUD widget.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ChallengePlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;

UCLASS()
class CHALLENGE_API AChallengePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Mapping contexts added to the local player at priority 0 (IMC_Default, IMC_MouseLook, IMC_Challenge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Input Mappings")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;

	/** HUD widget class created once on possess (Day 4 assigns WBP_HUD). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	UFUNCTION(BlueprintPure, Category = "UI")
	UUserWidget* GetHUDWidget() const { return HUDWidget; }

	/** Player action: show / hide the in-game Game Pass board. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void ToggleGamePassBoard();

	// ToDo Day 9: AmbientMusic (UAudioComponent) started on possess.

protected:
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UUserWidget> HUDWidget;

private:
	void EnsureHUD();
};
