// Challenge — AI controller shared by every enemy: sight + hearing perception written into blackboard keys,
// runs the pawn's (or its own) behaviour tree on possess. Parent of AIC_Bandit (Day 11).

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "ChallengeAIController.generated.h"

class UAISenseConfig_Hearing;
class UAISenseConfig_Sight;
class UBehaviorTree;

UCLASS()
class CHALLENGE_API AChallengeAIController : public AAIController
{
	GENERATED_BODY()

public:
	AChallengeAIController();

	/** Tree run on possess when the pawn (AChallengeEnemyCharacter::BehaviorTree) has none of its own. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge|AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	/** Team applied on possess when the pawn carries none (2 = bandits; the player has no team and reads as hostile). */
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI")
	uint8 DefaultTeamId = 2;

	/** Seconds after losing sight before TargetActor is cleared and the tree falls back to investigate / patrol. */
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI", meta = (ClampMin = "0"))
	float LoseTargetDelay = 4.f;

	// Blackboard keys written by perception — the names match BB_Bandit.
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI|Keys")
	FName TargetActorKey = TEXT("TargetActor");

	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI|Keys")
	FName LastKnownLocationKey = TEXT("LastKnownLocation");

	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI|Keys")
	FName NoiseLocationKey = TEXT("NoiseLocation");

	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI|Keys")
	FName HasNoiseKey = TEXT("bHasNoise");

	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI|Keys")
	FName CanSeePlayerKey = TEXT("bCanSeePlayer");

	/** Name key the tree writes (Patrol / Investigate / Chase / Melee); MarkDead writes DeadStateValue into it. */
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI|Keys")
	FName StateKey = TEXT("State");

	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI|Keys")
	FName DeadStateValue = TEXT("Dead");

	/** Seconds between checks that TargetActor still exists and is alive (0 disables). Day 13. */
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|AI", meta = (ClampMin = "0"))
	float ValidateTargetInterval = 0.5f;

	/** Runs Tree (its blackboard included). Returns false when there is nothing to run. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|AI")
	bool StartBehavior(UBehaviorTree* Tree);

	/** Forgets the target: clears TargetActor and bCanSeePlayer. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|AI")
	void ClearTarget();

	/** Consumes the last noise: clears bHasNoise and NoiseLocation. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|AI")
	void ClearNoise();

	/**
	 * The pawn died (Day 13): stops the behaviour tree for good (a Safe stop, nothing restarts it), stops movement,
	 * clears focus / target / noise and writes DeadStateValue into StateKey so the blackboard reads Dead.
	 */
	UFUNCTION(BlueprintCallable, Category = "Challenge|AI")
	void MarkDead();

	UFUNCTION(BlueprintPure, Category = "Challenge|AI")
	AActor* GetTargetActor() const;

	UFUNCTION(BlueprintPure, Category = "Challenge|AI")
	bool CanSeeTarget() const;

	UFUNCTION(BlueprintPure, Category = "Challenge|AI")
	bool HasNoise() const;

	UAISenseConfig_Sight* GetSightConfig() const { return SightConfig; }
	UAISenseConfig_Hearing* GetHearingConfig() const { return HearingConfig; }

protected:
	virtual void PostInitializeComponents() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	UFUNCTION()
	void HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	/** Sight: radius 2500, lose 3000, 70° cone, enemies + neutrals, max age 5 s (tune per Blueprint in the Perception component). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Challenge|AI")
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	/** Hearing: range 2500, enemies + neutrals, max age 4 s. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Challenge|AI")
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

private:
	bool IsHostile(const AActor* Actor) const;
	void HandleSight(AActor* Actor, const FAIStimulus& Stimulus);
	void HandleHearing(AActor* Actor, const FAIStimulus& Stimulus);
	/** Timer: forgets a TargetActor that was destroyed (the respawned player) or died - perception sends no stimulus for that. */
	void ValidateTarget();

	FTimerHandle LoseTargetTimerHandle;
	FTimerHandle ValidateTargetTimerHandle;
	/** Set by MarkDead: perception updates are ignored from then on (the ragdolled pawn still gets sensed / senses). */
	bool bDead = false;
};
