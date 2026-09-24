// Challenge — BT task: the enemy swings at the actor in an Object key (AChallengeEnemyCharacter::DoMeleeAttack —
// the melee ability when granted, else the plain sweep). Used by BT_ProbePatrol (Day 9) and BT_Bandit (Day 11).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTTask_ChallengeMeleeAttack.generated.h"

UCLASS()
class CHALLENGE_API UBTTask_ChallengeMeleeAttack : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTTask_ChallengeMeleeAttack();

	/** Yaw the pawn toward the target actor before the swing. */
	UPROPERTY(EditAnywhere, Category = "Melee")
	bool bFaceTarget = true;

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;
};
