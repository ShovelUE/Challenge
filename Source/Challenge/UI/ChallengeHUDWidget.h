// Challenge — native base of WBP_HUD (Day 6, closes the Day 4 carry-over): binds the four HUD widgets to the owning
// pawn's attribute set without Shovel's editor-only binding extension (packaging-safe), and rebinds whenever the
// controller possesses a new pawn (respawn at a checkpoint).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChallengeHUDWidget.generated.h"

class UAbilitySystemComponent;
class UProgressBar;
class UTextBlock;
struct FOnAttributeChangeData;

UCLASS()
class CHALLENGE_API UChallengeHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Rebinds the HUD to InPawn's attribute set (null unbinds). Called on construct and on every pawn change. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|HUD")
	void BindToPawn(APawn* InPawn);

	/** Pushes the current attribute values into the bars and texts. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|HUD")
	void RefreshAll();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "Challenge|HUD", meta = (BindWidget))
	TObjectPtr<UProgressBar> Health_Bar;

	UPROPERTY(BlueprintReadOnly, Category = "Challenge|HUD", meta = (BindWidget))
	TObjectPtr<UProgressBar> Stamina_Bar;

	UPROPERTY(BlueprintReadOnly, Category = "Challenge|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(BlueprintReadOnly, Category = "Challenge|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> StaminaText;

private:
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	void HandleHealthChanged(const FOnAttributeChangeData& Data);
	void HandleStaminaChanged(const FOnAttributeChangeData& Data);
	void RefreshHealth();
	void RefreshStamina();
	void UnbindAttributes();

	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;
	FDelegateHandle HealthHandle;
	FDelegateHandle MaxHealthHandle;
	FDelegateHandle StaminaHandle;
	FDelegateHandle MaxStaminaHandle;
};
