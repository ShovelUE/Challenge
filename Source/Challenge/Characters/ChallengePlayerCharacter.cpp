#include "Characters/ChallengePlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Challenge.h"
#include "ChallengeGameplayTags.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/ChallengeGameMode.h"
#include "Core/ChallengePlayerController.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GAS/ChallengeAbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Interaction/ChallengeInteractable.h"
#include "Interaction/ChallengeInteractionComponent.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "TimerManager.h"

AChallengePlayerCharacter::AChallengePlayerCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 500.f, 0.f);
	Movement->JumpZVelocity = 500.f;
	Movement->AirControl = 0.35f;
	Movement->MaxWalkSpeed = 500.f;
	Movement->MinAnalogWalkSpeed = 20.f;
	Movement->BrakingDecelerationWalking = 2000.f;
	Movement->BrakingDecelerationFalling = 1500.f;

	// Manny's root sits at the capsule centre; drop it to the feet and face +X.
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	StimuliSource = CreateDefaultSubobject<UAIPerceptionStimuliSourceComponent>(TEXT("StimuliSource"));

	InteractionComponent = CreateDefaultSubobject<UChallengeInteractionComponent>(TEXT("InteractionComponent"));
}

void AChallengePlayerCharacter::DoMove(float Right, float Forward)
{
	if (!Controller)
	{
		return;
	}

	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix YawMatrix(YawRotation);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Forward);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Right);
}

void AChallengePlayerCharacter::DoLook(float Yaw, float Pitch)
{
	if (!Controller)
	{
		return;
	}
	AddControllerYawInput(Yaw);
	AddControllerPitchInput(Pitch);
}

void AChallengePlayerCharacter::DoJumpStart()
{
	Jump();
}

void AChallengePlayerCharacter::DoJumpEnd()
{
	StopJumping();
}

void AChallengePlayerCharacter::DoInteract()
{
	AActor* Target = InteractionComponent ? InteractionComponent->GetFocusedInteractable() : nullptr;
	if (!Target)
	{
		Target = FindBestInteractable();
	}

	if (Target)
	{
		IChallengeInteractable::Execute_Interact(Target, this);
	}
	else
	{
		UE_LOG(LogChallenge, Verbose, TEXT("%s: nothing to interact with"), *GetName());
	}
}

void AChallengePlayerCharacter::DoAttack()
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

	PerformMeleeSweep(FallbackMeleeRange, FallbackMeleeRadius, FallbackMeleeDamage, nullptr);
}

void AChallengePlayerCharacter::DoToggleBoard()
{
	if (AChallengePlayerController* PC = GetController<AChallengePlayerController>())
	{
		PC->ToggleGamePassBoard();
	}
}

void AChallengePlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (StimuliSource)
	{
		StimuliSource->RegisterForSense(UAISense_Sight::StaticClass());
		StimuliSource->RegisterForSense(UAISense_Hearing::StaticClass());
		StimuliSource->RegisterWithPerceptionSystem();
	}
}

void AChallengePlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogChallenge, Error, TEXT("%s: no EnhancedInputComponent (check DefaultInput.ini)"), *GetName());
		return;
	}

	if (JumpAction)
	{
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &AChallengePlayerCharacter::DoJumpStart);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &AChallengePlayerCharacter::DoJumpEnd);
	}
	if (MoveAction)
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AChallengePlayerCharacter::Move);
	}
	if (LookAction)
	{
		Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AChallengePlayerCharacter::Look);
	}
	if (MouseLookAction)
	{
		Input->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AChallengePlayerCharacter::Look);
	}
	if (InteractAction)
	{
		Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AChallengePlayerCharacter::DoInteract);
	}
	if (AttackAction)
	{
		Input->BindAction(AttackAction, ETriggerEvent::Started, this, &AChallengePlayerCharacter::DoAttack);
	}
	if (ToggleBoardAction)
	{
		Input->BindAction(ToggleBoardAction, ETriggerEvent::Started, this, &AChallengePlayerCharacter::DoToggleBoard);
	}
}

void AChallengePlayerCharacter::OnDeath_Implementation()
{
	Super::OnDeath_Implementation();

	GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &AChallengePlayerCharacter::RequestRespawn, FMath::Max(RespawnDelay, 0.01f), false);
	UE_LOG(LogChallenge, Log, TEXT("%s: respawn in %.1f s"), *GetName(), RespawnDelay);
}

void AChallengePlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	DoMove(Axis.X, Axis.Y);
}

void AChallengePlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	DoLook(Axis.X, Axis.Y);
}

AActor* AChallengePlayerCharacter::FindBestInteractable() const
{
	TArray<AActor*> Overlapping;
	GetOverlappingActors(Overlapping);

	AActor* Best = nullptr;
	double BestDistSq = TNumericLimits<double>::Max();
	const FVector Origin = GetActorLocation();
	for (AActor* Candidate : Overlapping)
	{
		if (!Candidate || !Candidate->Implements<UChallengeInteractable>())
		{
			continue;
		}
		const double DistSq = FVector::DistSquared(Origin, Candidate->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Candidate;
		}
	}
	return Best;
}

void AChallengePlayerCharacter::RequestRespawn()
{
	AChallengeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AChallengeGameMode>() : nullptr;
	AController* OwningController = GetController();
	if (!GameMode || !OwningController)
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: cannot respawn (game mode %s, controller %s)"), *GetName(), *GetNameSafe(GameMode), *GetNameSafe(OwningController));
		return;
	}

	// Destroys this pawn and spawns a fresh one at the active checkpoint.
	GameMode->RespawnPlayer(OwningController);
}
