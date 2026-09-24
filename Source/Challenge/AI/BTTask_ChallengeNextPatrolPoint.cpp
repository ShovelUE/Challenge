#include "AI/BTTask_ChallengeNextPatrolPoint.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "Characters/ChallengeEnemyCharacter.h"
#include "NavigationSystem.h"

UBTTask_ChallengeNextPatrolPoint::UBTTask_ChallengeNextPatrolPoint()
{
	NodeName = TEXT("Next Patrol Point");

	BlackboardKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_ChallengeNextPatrolPoint, BlackboardKey));
	BlackboardKey.SelectedKeyName = TEXT("PatrolLocation");

	PatrolIndexKey.AddIntFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_ChallengeNextPatrolPoint, PatrolIndexKey));
	PatrolIndexKey.AllowNoneAsValue(true);
	PatrolIndexKey.SelectedKeyName = TEXT("PatrolIndex");
}

EBTNodeResult::Type UBTTask_ChallengeNextPatrolPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const AAIController* Controller = OwnerComp.GetAIOwner();
	AChallengeEnemyCharacter* Enemy = Controller ? Cast<AChallengeEnemyCharacter>(Controller->GetPawn()) : nullptr;
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Enemy || !Blackboard)
	{
		return EBTNodeResult::Failed;
	}

	FVector Target = FVector::ZeroVector;
	int32 Index = -1;
	if (const AActor* Point = Enemy->GetNextPatrolPoint())
	{
		Target = Point->GetActorLocation();
		Index = Enemy->GetPatrolIndex();
	}
	else if (!UNavigationSystemV1::K2_GetRandomReachablePointInRadius(Enemy, Enemy->GetHomeLocation(), Target, WanderRadius))
	{
		return EBTNodeResult::Failed;
	}

	Blackboard->SetValueAsVector(BlackboardKey.SelectedKeyName, Target);
	if (PatrolIndexKey.IsSet())
	{
		Blackboard->SetValueAsInt(PatrolIndexKey.SelectedKeyName, Index);
	}
	return EBTNodeResult::Succeeded;
}

FString UBTTask_ChallengeNextPatrolPoint::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s\nnext PatrolPoints entry -> %s (wander %.0f cm around home when none)"),
		*Super::GetStaticDescription(), *BlackboardKey.SelectedKeyName.ToString(), WanderRadius);
}

void UBTTask_ChallengeNextPatrolPoint::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);

	if (UBlackboardData* BlackboardAsset = GetBlackboardAsset())
	{
		PatrolIndexKey.ResolveSelectedKey(*BlackboardAsset);
	}
}
