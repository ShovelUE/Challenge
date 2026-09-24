// Challenge — player controller: registers Enhanced Input mapping contexts and owns the HUD widget.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ChallengePlayerController.generated.h"

class UAudioComponent;
class UChallengeGamePassBoardWidget;
class UInputMappingContext;
class USoundBase;
class UUserWidget;

UCLASS()
class CHALLENGE_API AChallengePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Mapping contexts added to the local player at priority 0 (IMC_Default, IMC_MouseLook, IMC_Challenge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input|Input Mappings")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;

	/** HUD widget class created once on possess (Day 4 assigns WBP_HUD; Day 6 reparents it to UChallengeHUDWidget). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	/** Game Pass board widget class, toggled with Tab or the board sign (Day 6 assigns WBP_GamePassBoard). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UChallengeGamePassBoardWidget> BoardWidgetClass;

	UFUNCTION(BlueprintPure, Category = "UI")
	UUserWidget* GetHUDWidget() const { return HUDWidget; }

	/** Player action: show / hide the in-game Game Pass board (created lazily from BoardWidgetClass). */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void ToggleGamePassBoard();

	UFUNCTION(BlueprintPure, Category = "UI")
	bool IsGamePassBoardVisible() const { return bBoardVisible; }

	/** 2D ambient bed started once on possess (Day 9 assigns MS_WindLoop; Day 12's campfire music can duck it). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> AmbientMusic;

	UPROPERTY(EditDefaultsOnly, Category = "Audio", meta = (ClampMin = "0", ClampMax = "1"))
	float AmbientMusicVolume = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Audio", meta = (ClampMin = "0"))
	float AmbientMusicFadeIn = 3.f;

	/** Player action: start the ambient bed (no-op while it plays or when AmbientMusic is unset). */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void StartAmbientMusic();

	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void StopAmbientMusic(float FadeOut = 1.f);

	UFUNCTION(BlueprintPure, Category = "Audio")
	bool IsAmbientMusicPlaying() const;

	/** Mirrors the component state for samplers (true from StartAmbientMusic until StopAmbientMusic). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Audio")
	bool bAmbientMusicPlaying = false;

protected:
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UAudioComponent> AmbientMusicComponent;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UUserWidget> HUDWidget;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UChallengeGamePassBoardWidget> BoardWidget;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "UI")
	bool bBoardVisible = false;

private:
	/** Creates the HUD once; returns true when it was created by this call. */
	bool EnsureHUD();
};
