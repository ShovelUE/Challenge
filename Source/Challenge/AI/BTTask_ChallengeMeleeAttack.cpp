#include "AI/BTTask_ChallengeMeleeAttack.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Characters/ChallengeEnemyCharacter.h"

UBTTask_ChallengeMeleeAttack::UBTTask_ChallengeMeleeAttack()
{
	NodeName = TEXT("Melee Attack");

	BlackboardKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_ChallengeMeleeAttack, BlackboardKey), AActor::StaticClass());
	BlackboardKey.AllowNoneAsValue(true);
	BlackboardKey.SelectedKeyName = TEXT("TargetActor");
}

EBTNodeResult::Type UBTTask_ChallengeMeleeAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const AAIController* Controller = OwnerComp.GetAIOwner();
	AChallengeEnemyCharacter* Enemy = Controller ? Cast<AChallengeEnemyCharacter>(Controller->GetPawn()) : nullptr;
	if (!Enemy || Enemy->IsDead())
	{
		return EBTNodeResult::Failed;
	}

	if (bFaceTarget && BlackboardKey.IsSet())
	{
		const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
		const AActor* Target = Blackboard ? Cast<AActor>(Blackboard->GetValueAsObject(BlackboardKey.SelectedKeyName)) : nullptr;
		if (Target)
		{
			FVector ToTarget = Target->GetActorLocation() - Enemy->GetActorLocation();
			ToTarget.Z = 0.0;
			if (!ToTarget.IsNearlyZero())
			{
				Enemy->SetActorRotation(ToTarget.Rotation());
			}
		}
	}

	Enemy->DoMeleeAttack();
	return EBTNodeResult::Succeeded;
}

FString UBTTask_ChallengeMeleeAttack::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s\nDoMeleeAttack%s"), *Super::GetStaticDescription(),
		bFaceTarget ? *FString::Printf(TEXT(", facing %s"), *BlackboardKey.SelectedKeyName.ToString()) : TEXT(""));
}
