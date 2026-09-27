#include "Characters/ChallengeEnemyCharacter.h"

#include "AI/ChallengeAIController.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "ChallengeGameplayTags.h"
#include "Components/SkeletalMeshComponent.h"
#include "GAS/ChallengeAbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AChallengeEnemyCharacter::AChallengeEnemyCharacter()
{
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AChallengeAIController::StaticClass();

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 360.f, 0.f);
	Movement->MaxWalkSpeed = 300.f;

	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
}

void AChallengeEnemyCharacter::DoMeleeAttack()
{
	if (IsDead())
	{
		return;
	}

	if (AbilitySystemComponent
		&& AbilitySystemComponent->TryActivateAbilitiesByTag(FGameplayTagContainer(ChallengeTags::Ability_Attack_Melee.GetTag())))
	{
		return;
	}

	PerformMeleeSweep(MeleeRange, MeleeRadius, MeleeDamage, nullptr);
}

AActor* AChallengeEnemyCharacter::GetNextPatrolPoint()
{
	TArray<AActor*> Valid;
	for (const TObjectPtr<AActor>& Point : PatrolPoints)
	{
		if (Point)
		{
			Valid.Add(Point);
		}
	}
	if (Valid.IsEmpty())
	{
		return nullptr;
	}

	PatrolIndex = (PatrolIndex + 1) % Valid.Num();
	return Valid[PatrolIndex];
}

void AChallengeEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	HomeLocation = GetActorLocation();
}

void AChallengeEnemyCharacter::OnDeath_Implementation()
{
	Super::OnDeath_Implementation();

	if (AChallengeAIController* AI = Cast<AChallengeAIController>(GetController()))
	{
		AI->MarkDead();
	}
	else if (AAIController* PlainAI = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = PlainAI->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("dead"));
		}
		PlainAI->StopMovement();
	}

	// Ragdoll. The engine's Ragdoll profile ignores Pawn and Visibility, so the body no longer blocks the player or traces.
	USkeletalMeshComponent* Body = GetMesh();
	Body->SetCollisionProfileName(TEXT("Ragdoll"));
	Body->SetSimulatePhysics(true);
}
