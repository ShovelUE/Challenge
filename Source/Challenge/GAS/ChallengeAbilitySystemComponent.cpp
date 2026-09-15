#include "GAS/ChallengeAbilitySystemComponent.h"

#include "Abilities/GameplayAbility.h"
#include "Challenge.h"
#include "GameplayEffect.h"

void UChallengeAbilitySystemComponent::GrantStartup()
{
	AActor* Owner = GetOwner();
	if (bStartupGranted || !Owner || !Owner->HasAuthority())
	{
		return;
	}
	bStartupGranted = true;

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : StartupAbilities)
	{
		if (AbilityClass)
		{
			GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, Owner));
		}
	}

	for (const TSubclassOf<UGameplayEffect>& EffectClass : StartupEffects)
	{
		if (!EffectClass)
		{
			continue;
		}
		FGameplayEffectContextHandle Context = MakeEffectContext();
		Context.AddSourceObject(Owner);
		const FGameplayEffectSpecHandle Spec = MakeOutgoingSpec(EffectClass, 1.f, Context);
		if (Spec.IsValid())
		{
			ApplyGameplayEffectSpecToSelf(*Spec.Data);
		}
	}

	UE_LOG(LogChallenge, Log, TEXT("%s: granted %d startup abilities, %d startup effects"),
		*GetNameSafe(Owner), StartupAbilities.Num(), StartupEffects.Num());
}
