#include "Core/ChallengePlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Challenge.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "UI/ChallengeGamePassBoardWidget.h"
#include "UI/ChallengeHUDWidget.h"

void AChallengePlayerController::ToggleGamePassBoard()
{
	if (!IsLocalPlayerController())
	{
		return;
	}

	if (!BoardWidget)
	{
		if (!BoardWidgetClass)
		{
			UE_LOG(LogChallenge, Warning, TEXT("%s: BoardWidgetClass is not set; the Game Pass board cannot open"), *GetName());
			return;
		}
		BoardWidget = CreateWidget<UChallengeGamePassBoardWidget>(this, BoardWidgetClass);
		if (!BoardWidget)
		{
			return;
		}
		BoardWidget->AddToViewport(10);
	}

	bBoardVisible = !bBoardVisible;
	BoardWidget->SetVisibility(bBoardVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bBoardVisible)
	{
		UE_LOG(LogChallenge, Log, TEXT("GamePassBoard shown (%d rows)"), BoardWidget->GetRowCount());
	}
	else
	{
		UE_LOG(LogChallenge, Log, TEXT("GamePassBoard hidden"));
	}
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

	// A freshly created HUD binds itself in NativeConstruct; an existing one is rebound here (respawn, Day 6).
	if (!EnsureHUD())
	{
		if (UChallengeHUDWidget* HUD = Cast<UChallengeHUDWidget>(HUDWidget))
		{
			HUD->BindToPawn(InPawn);
		}
	}
}

bool AChallengePlayerController::EnsureHUD()
{
	if (HUDWidget || !HUDWidgetClass || !IsLocalPlayerController())
	{
		return false;
	}

	HUDWidget = CreateWidget<UUserWidget>(this, HUDWidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToViewport();
	}
	return HUDWidget != nullptr;
}
