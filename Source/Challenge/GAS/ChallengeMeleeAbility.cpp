#include "GAS/ChallengeMeleeAbility.h"

#include "Challenge.h"
#include "ChallengeGameplayTags.h"
#include "Characters/ChallengeCharacterBase.h"

UChallengeMeleeAbility::UChallengeMeleeAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(ChallengeTags::Ability_Attack_Melee.GetTag());
	SetAssetTags(AssetTags);

	ActivationBlockedTags.AddTag(ChallengeTags::State_Dead.GetTag());
}

void UChallengeMeleeAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AChallengeCharacterBase* Avatar = ActorInfo ? Cast<AChallengeCharacterBase>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (Avatar)
	{
		const int32 Victims = Avatar->PerformMeleeSweep(Range, Radius, Damage, DamageEffect);
		UE_LOG(LogChallenge, Verbose, TEXT("%s: %s hit %d"), *GetName(), *Avatar->GetName(), Victims);
	}
	else
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: avatar is not a ChallengeCharacterBase"), *GetName());
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
