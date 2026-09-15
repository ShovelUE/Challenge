#include "Core/ChallengePlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Challenge.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

void AChallengePlayerController::ToggleGamePassBoard()
{
	// ToDo Day 6: create / toggle WBP_GamePassBoard (rows from DT_GamePass).
	UE_LOG(LogChallenge, Log, TEXT("ToggleGamePassBoard: the board widget arrives on Day 6"));
}

void AChallengePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!IsLocalPlayerController())
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem)
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: no EnhancedInput local player subsystem"), *GetName());
		return;
	}

	for (const TObjectPtr<UInputMappingContext>& Context : DefaultMappingContexts)
	{
		if (Context)
		{
			Subsystem->AddMappingContext(Context, 0);
		}
	}
	UE_LOG(LogChallenge, Log, TEXT("%s: %d mapping contexts registered"), *GetName(), DefaultMappingContexts.Num());
}

void AChallengePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	EnsureHUD();
}

void AChallengePlayerController::EnsureHUD()
{
	if (HUDWidget || !HUDWidgetClass || !IsLocalPlayerController())
	{
		return;
	}

	HUDWidget = CreateWidget<UUserWidget>(this, HUDWidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToViewport();
	}
}
