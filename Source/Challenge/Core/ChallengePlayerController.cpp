#include "Core/ChallengePlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Challenge.h"
#include "Components/AudioComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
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

void AChallengePlayerController::StartAmbientMusic()
{
	if (!IsLocalPlayerController() || IsAmbientMusicPlaying())
	{
		return;
	}
	if (!AmbientMusic)
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: AmbientMusic is not set; no ambient bed"), *GetName());
		return;
	}

	AmbientMusicComponent = UGameplayStatics::SpawnSound2D(this, AmbientMusic, AmbientMusicVolume, 1.f, 0.f, nullptr, false, false);
	if (!AmbientMusicComponent)
	{
		return;
	}
	if (AmbientMusicFadeIn > 0.f)
	{
		AmbientMusicComponent->FadeIn(AmbientMusicFadeIn, 1.f);
	}
	bAmbientMusicPlaying = true;
	UE_LOG(LogChallenge, Log, TEXT("AmbientMusic started: %s (volume %.2f, fade %.1f s)"), *AmbientMusic->GetName(), AmbientMusicVolume, AmbientMusicFadeIn);
}

void AChallengePlayerController::StopAmbientMusic(float FadeOut)
{
	if (AmbientMusicComponent)
	{
		AmbientMusicComponent->FadeOut(FMath::Max(FadeOut, 0.f), 0.f);
	}
	bAmbientMusicPlaying = false;
}

bool AChallengePlayerController::IsAmbientMusicPlaying() const
{
	return AmbientMusicComponent && AmbientMusicComponent->IsPlaying();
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

	StartAmbientMusic();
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
