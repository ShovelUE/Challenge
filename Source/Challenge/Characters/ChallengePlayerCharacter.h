// Challenge — the player: third-person camera, Enhanced Input bindings, and the public Do* actions that
// input, UI and Python can all drive.

#pragma once

#include "CoreMinimal.h"
#include "Characters/ChallengeCharacterBase.h"
#include "ChallengePlayerCharacter.generated.h"

class UAIPerceptionStimuliSourceComponent;
class UCameraComponent;
class UChallengeInteractionComponent;
class UInputAction;
class USpringArmComponent;
struct FInputActionValue;

UCLASS()
class CHALLENGE_API AChallengePlayerCharacter : public AChallengeCharacterBase
{
	GENERATED_BODY()

public:
	AChallengePlayerCharacter();

	/** Move relative to the control rotation: Right = strafe, Forward = along the camera yaw. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void DoMove(float Right, float Forward);

	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void DoLook(float Yaw, float Pitch);

	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void DoJumpStart();

	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void DoJumpEnd();

	/** Uses the focused interactable (prompt component), else the nearest overlapping ChallengeInteractable. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void DoInteract();

	/** Activates the melee ability (Ability.Attack.Melee); falls back to a plain sweep when none is granted. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void DoAttack();

	UFUNCTION(BlueprintCallable, Category = "Challenge|Actions")
	virtual void DoToggleBoard();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MouseLookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ToggleBoardAction;

	/** Used by DoAttack while no melee ability is granted (Day 4 grants GA_MeleeAttack). */
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|Melee")
	float FallbackMeleeRange = 300.f;

	UPROPERTY(EditDefaultsOnly, Category = "Challenge|Melee")
	float FallbackMeleeRadius = 80.f;

	UPROPERTY(EditDefaultsOnly, Category = "Challenge|Melee")
	float FallbackMeleeDamage = 25.f;

	/** Seconds between death and the respawn at the active checkpoint (Day 6). */
	UPROPERTY(EditDefaultsOnly, Category = "Challenge|Respawn")
	float RespawnDelay = 1.0f;

	USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	UChallengeInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Base death handling, then a RespawnDelay timer into AChallengeGameMode::RespawnPlayer. */
	virtual void OnDeath_Implementation() override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Makes the player visible to AI sight and audible to AI hearing (Day 9 / 11). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UAIPerceptionStimuliSourceComponent> StimuliSource;

	/** Interaction prompt (Day 5): overlap an interactable -> prompt widget; DoInteract prefers its focused actor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UChallengeInteractionComponent> InteractionComponent;

private:
	AActor* FindBestInteractable() const;
	void RequestRespawn();

	FTimerHandle RespawnTimerHandle;
};
