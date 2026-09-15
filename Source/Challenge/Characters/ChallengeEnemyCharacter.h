// Challenge — enemy character: AI-possessed, patrol points, melee attack. Parent of BP_TrainingDummy (Day 4)
// and BP_Bandit (Day 11).

#pragma once

#include "CoreMinimal.h"
#include "Characters/ChallengeCharacterBase.h"
#include "ChallengeEnemyCharacter.generated.h"

UCLASS()
class CHALLENGE_API AChallengeEnemyCharacter : public AChallengeCharacterBase
{
	GENERATED_BODY()

public:
	AChallengeEnemyCharacter();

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

	// ToDo Day 9: AChallengeAIController, BTTask_ChallengeMeleeAttack and BTTask_ChallengeNextPatrolPoint call these.

private:
	int32 PatrolIndex = -1;
};
