// Challenge — ability system component with startup grants (abilities + effects) applied once per avatar.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "ChallengeAbilitySystemComponent.generated.h"

class UGameplayAbility;
class UGameplayEffect;

UCLASS(ClassGroup = (Challenge), meta = (BlueprintSpawnableComponent))
class CHALLENGE_API UChallengeAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	/** Abilities granted on the authority when the avatar initialises (Day 4: GA_MeleeAttack). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;

	/** Effects applied once at startup (attribute initialisers, regen). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayEffect>> StartupEffects;

	/** Grants StartupAbilities and applies StartupEffects. Safe to call repeatedly; runs once. */
	UFUNCTION(BlueprintCallable, Category = "GAS")
	void GrantStartup();

	UFUNCTION(BlueprintPure, Category = "GAS")
	bool HasGrantedStartup() const { return bStartupGranted; }

private:
	bool bStartupGranted = false;
};
