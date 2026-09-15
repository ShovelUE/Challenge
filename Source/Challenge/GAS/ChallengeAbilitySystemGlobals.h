// Challenge — project AbilitySystemGlobals (registered in DefaultGame.ini under GameplayAbilitiesDeveloperSettings).
// Scaffolded by gas.bootstrap_gas_foundation, rebased onto UAbilitySystemGlobals (the generator assumed ComboGraph).

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemGlobals.h"
#include "ChallengeAbilitySystemGlobals.generated.h"

UCLASS(Config = Game)
class CHALLENGE_API UChallengeAbilitySystemGlobals : public UAbilitySystemGlobals
{
	GENERATED_BODY()

public:
	UChallengeAbilitySystemGlobals();

	// ToDo: override AllocGameplayEffectContext() with a project context once cues need hit locations.
};
