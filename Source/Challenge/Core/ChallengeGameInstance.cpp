#include "Core/ChallengeGameInstance.h"

#include "AbilitySystemGlobals.h"
#include "Challenge.h"

void UChallengeGameInstance::Init()
{
	Super::Init();

	// UE 5.8 initialises the globals on first UAbilitySystemGlobals::Get(); the guard keeps this idempotent.
	UAbilitySystemGlobals& Globals = UAbilitySystemGlobals::Get();
	if (!Globals.IsAbilitySystemGlobalsInitialized())
	{
		Globals.InitGlobalData();
	}

	UE_LOG(LogChallenge, Log, TEXT("ChallengeGameInstance ready (AbilitySystemGlobals: %s)"), *GetNameSafe(&Globals));
}
