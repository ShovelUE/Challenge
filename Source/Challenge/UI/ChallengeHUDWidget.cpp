#include "UI/ChallengeHUDWidget.h"

#include "AbilitySystemComponent.h"
#include "Challenge.h"
#include "Characters/ChallengeCharacterBase.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GAS/ChallengeAttributeSet.h"
#include "GameFramework/PlayerController.h"

void UChallengeHUDWidget::BindToPawn(APawn* InPawn)
{
	UnbindAttributes();

	const AChallengeCharacterBase* Character = Cast<AChallengeCharacterBase>(InPawn);
	UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		UE_LOG(LogChallenge, Verbose, TEXT("%s: no ability system on %s; the HUD shows defaults"), *GetName(), *GetNameSafe(InPawn));
		RefreshAll();
		return;
	}

	BoundASC = ASC;
	HealthHandle = ASC->GetGameplayAttributeValueChangeDelegate(UChallengeAttributeSet::GetHealthAttribute())
		.AddUObject(this, &UChallengeHUDWidget::HandleHealthChanged);
	MaxHealthHandle = ASC->GetGameplayAttributeValueChangeDelegate(UChallengeAttributeSet::GetMaxHealthAttribute())
		.AddUObject(this, &UChallengeHUDWidget::HandleHealthChanged);
	StaminaHandle = ASC->GetGameplayAttributeValueChangeDelegate(UChallengeAttributeSet::GetStaminaAttribute())
		.AddUObject(this, &UChallengeHUDWidget::HandleStaminaChanged);
	MaxStaminaHandle = ASC->GetGameplayAttributeValueChangeDelegate(UChallengeAttributeSet::GetMaxStaminaAttribute())
		.AddUObject(this, &UChallengeHUDWidget::HandleStaminaChanged);

	RefreshAll();
	UE_LOG(LogChallenge, Log, TEXT("%s: HUD bound to %s"), *GetName(), *GetNameSafe(InPawn));
}

void UChallengeHUDWidget::RefreshAll()
{
	RefreshHealth();
	RefreshStamina();
}

void UChallengeHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &UChallengeHUDWidget::HandlePossessedPawnChanged);
	}
	BindToPawn(GetOwningPlayerPawn());
}

void UChallengeHUDWidget::NativeDestruct()
{
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &UChallengeHUDWidget::HandlePossessedPawnChanged);
	}
	UnbindAttributes();
	Super::NativeDestruct();
}

void UChallengeHUDWidget::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	BindToPawn(NewPawn);
}

void UChallengeHUDWidget::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	RefreshHealth();
}

void UChallengeHUDWidget::HandleStaminaChanged(const FOnAttributeChangeData& Data)
{
	RefreshStamina();
}

void UChallengeHUDWidget::RefreshHealth()
{
	float Health = 0.f;
	float MaxHealth = 0.f;
	if (const UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		Health = ASC->GetNumericAttribute(UChallengeAttributeSet::GetHealthAttribute());
		MaxHealth = ASC->GetNumericAttribute(UChallengeAttributeSet::GetMaxHealthAttribute());
	}

	if (Health_Bar)
	{
		Health_Bar->SetPercent(MaxHealth > 0.f ? FMath::Clamp(Health / MaxHealth, 0.f, 1.f) : 0.f);
	}
	if (HealthText)
	{
		HealthText->SetText(FText::AsNumber(FMath::RoundToInt(Health)));
	}
}

void UChallengeHUDWidget::RefreshStamina()
{
	float Stamina = 0.f;
	float MaxStamina = 0.f;
	if (const UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		Stamina = ASC->GetNumericAttribute(UChallengeAttributeSet::GetStaminaAttribute());
		MaxStamina = ASC->GetNumericAttribute(UChallengeAttributeSet::GetMaxStaminaAttribute());
	}

	if (Stamina_Bar)
	{
		Stamina_Bar->SetPercent(MaxStamina > 0.f ? FMath::Clamp(Stamina / MaxStamina, 0.f, 1.f) : 0.f);
	}
	if (StaminaText)
	{
		StaminaText->SetText(FText::AsNumber(FMath::RoundToInt(Stamina)));
	}
}

void UChallengeHUDWidget::UnbindAttributes()
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UChallengeAttributeSet::GetHealthAttribute()).Remove(HealthHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UChallengeAttributeSet::GetMaxHealthAttribute()).Remove(MaxHealthHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UChallengeAttributeSet::GetStaminaAttribute()).Remove(StaminaHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UChallengeAttributeSet::GetMaxStaminaAttribute()).Remove(MaxStaminaHandle);
	}
	BoundASC.Reset();
	HealthHandle.Reset();
	MaxHealthHandle.Reset();
	StaminaHandle.Reset();
	MaxStaminaHandle.Reset();
}
