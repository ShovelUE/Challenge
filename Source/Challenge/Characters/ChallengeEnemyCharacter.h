// Challenge — enemy character: AI-possessed, patrol points, melee attack. Parent of BP_TrainingDummy (Day 4)
// and BP_Bandit (Day 11).

#pragma once

#include "CoreMinimal.h"
#include "Characters/ChallengeCharacterBase.h"
#include "GenericTeamAgentInterface.h"
#include "ChallengeEnemyCharacter.generated.h"

class UBehaviorTree;

UCLASS()
class CHALLENGE_API AChallengeEnemyCharacter : public AChallengeCharacterBase, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	AChallengeEnemyCharacter();

	//~ IGenericTeamAgentInterface (the pawn's team is what AI perception reads; the controller adopts it on possess)
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamId) override { TeamId = NewTeamId.GetId(); }
	virtual FGenericTeamId GetGenericTeamId() const override { return FGenericTeamId(TeamId); }

	/** Behaviour tree run by AChallengeAIController on possess (overrides the controller's default tree). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Challenge|AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	/** Generic team (2 = bandits): perception ignores friendlies, so bandits never hunt each other. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Challenge|AI")
	uint8 TeamId = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Challenge|Melee", meta = (ClampMin = "0"))
	float MeleeRange = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Challenge|Melee", meta = (ClampMin = "0"))
	float MeleeRadius = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Challenge|Melee", meta = (ClampMin = "0"))
	float MeleeDamage = 10.f;

	/** Level actors (TargetPoints) visited in order by the patrol branch. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Challenge|AI")
	TArray<TObjectPtr<AActor>> PatrolPoints;

	/** Activates the melee ability or falls back to a plain sweep with MeleeRange / MeleeDamage. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void DoMeleeAttack();

	/** Advances the patrol index and returns the next point (null when none are set). */
	UFUNCTION(BlueprintCallable, Category = "Challenge|AI")
	AActor* GetNextPatrolPoint();

	UFUNCTION(BlueprintPure, Category = "Challenge|AI")
	int32 GetPatrolIndex() const { return PatrolIndex; }

	/** World location at BeginPlay — the wander centre while there are no patrol points. */
	UFUNCTION(BlueprintPure, Category = "Challenge|AI")
	FVector GetHomeLocation() const { return HomeLocation; }

	// Day 9: AChallengeAIController runs BehaviorTree; BTTask_ChallengeMeleeAttack calls DoMeleeAttack and
	// BTTask_ChallengeNextPatrolPoint calls GetNextPatrolPoint / GetHomeLocation.

protected:
	virtual void BeginPlay() override;
	/** Day 13: stops the AI brain for good (AChallengeAIController::MarkDead) and ragdolls the mesh. */
	virtual void OnDeath_Implementation() override;

private:
	int32 PatrolIndex = -1;
	FVector HomeLocation = FVector::ZeroVector;
};
