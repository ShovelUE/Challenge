// Challenge — BT task: writes the enemy's next patrol point (or a random reachable point around its home when it
// has none) into a Vector key. Used by BT_ProbePatrol (Day 9) and BT_Bandit (Day 11).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTTask_ChallengeNextPatrolPoint.generated.h"

UCLASS()
class CHALLENGE_API UBTTask_ChallengeNextPatrolPoint : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTTask_ChallengeNextPatrolPoint();

	/** Optional Int key that receives the patrol index (-1 while wandering). */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector PatrolIndexKey;

	/** Radius (cm) around the pawn's home location used when it has no PatrolPoints. */
	UPROPERTY(EditAnywhere, Category = "Patrol", meta = (ClampMin = "0"))
	float WanderRadius = 800.f;

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;

protected:
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
};
