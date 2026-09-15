// Challenge — melee ability base. Commits, asks the avatar for a forward sphere sweep, ends.
// Parent of GA_MeleeAttack (Day 4) and GA_BanditStrike (Day 11).

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "ChallengeMeleeAbility.generated.h"

class UGameplayEffect;

UCLASS(Blueprintable)
class CHALLENGE_API UChallengeMeleeAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UChallengeMeleeAbility();

	/** Effect applied to every victim. When unset, Damage is applied straight to Health. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee")
	TSubclassOf<UGameplayEffect> DamageEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0"))
	float Range = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0"))
	float Radius = 80.f;

	/** Fallback damage when DamageEffect is unset. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0"))
	float Damage = 25.f;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
