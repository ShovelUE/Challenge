// Challenge — character base shared by the player and enemies: owns the ability system component and
// attribute set, exposes health helpers and the melee sweep, reports footstep noise to AI hearing.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "ChallengeCharacterBase.generated.h"

class UChallengeAbilitySystemComponent;
class UChallengeAttributeSet;
class UGameplayEffect;
class USoundBase;
struct FOnAttributeChangeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChallengeCharacterDied, AChallengeCharacterBase*, DeadCharacter);

UCLASS(Abstract)
class CHALLENGE_API AChallengeCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AChallengeCharacterBase();

	//~ IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category = "Challenge|GAS")
	UChallengeAttributeSet* GetAttributeSet() const { return AttributeSet; }

	/** Adds Delta to Health (negative = damage). The attribute set clamps to [0, MaxHealth]. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	void ApplyHealth(float Delta);

	UFUNCTION(BlueprintPure, Category = "Challenge|GAS")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category = "Challenge|GAS")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Challenge|GAS")
	bool IsDead() const { return bDead; }

	/**
	 * Sphere-sweeps Range cm forward and damages every other ChallengeCharacterBase hit.
	 * Applies DamageEffect through GAS when set, otherwise ApplyHealth(-Damage). Reports an "Attack" noise.
	 * Day 13: members of the attacker's own generic team are skipped (bandits never hurt bandits); an attacker
	 * without a team (the player) hits everyone.
	 * @return number of victims hit
	 */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	int32 PerformMeleeSweep(float Range, float Radius, float Damage, TSubclassOf<UGameplayEffect> DamageEffect);

	UPROPERTY(BlueprintAssignable, Category = "Challenge|GAS")
	FOnChallengeCharacterDied OnDied;

	/** Loudness reported to AI hearing every footstep tick while moving on the ground. */
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|Noise")
	float FootstepLoudness = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Challenge|Noise")
	float FootstepMaxRange = 1200.f;

	/** Played attached to the root on every melee sweep (Day 9 assigns MS_AttackWhoosh, bound to AI hearing). */
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|Audio")
	TObjectPtr<USoundBase> AttackSound;

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Called once when Health reaches zero. Native adds State.Dead and disables movement; Blueprints extend it. */
	UFUNCTION(BlueprintNativeEvent, Category = "Challenge|GAS")
	void OnDeath();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Challenge|GAS")
	TObjectPtr<UChallengeAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Challenge|GAS")
	TObjectPtr<UChallengeAttributeSet> AttributeSet;

private:
	void InitializeAbilitySystem();
	void HandleHealthChanged(const FOnAttributeChangeData& Data);
	void FootstepTick();

	bool bAbilitySystemInitialized = false;
	bool bDead = false;
	FTimerHandle FootstepTimerHandle;
};
