// Challenge — native gameplay tag definitions (must live in a .cpp).

#include "ChallengeGameplayTags.h"

namespace ChallengeTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack_Melee, "Ability.Attack.Melee", "Melee attack ability (player and bandits).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Damage, "Effect.Damage", "Applied by damage gameplay effects.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Heal, "Effect.Heal", "Applied by healing gameplay effects (campfire).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "Owner has zero health; blocks ability activation.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Team_Player, "Team.Player", "Player faction.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Team_Bandit, "Team.Bandit", "Bandit faction (hostile AI).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Attack_Impact, "GameplayCue.Attack.Impact", "Burst cue fired on a melee hit.");
}
