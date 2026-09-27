#include "AI/ChallengeAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Challenge.h"
#include "Characters/ChallengeCharacterBase.h"
#include "Characters/ChallengeEnemyCharacter.h"
#include "GenericTeamAgentInterface.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "TimerManager.h"

AChallengeAIController::AChallengeAIController()
{
	SetPerceptionComponent(*CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerception")));

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 2500.f;
	SightConfig->LoseSightRadius = 3000.f;
	SightConfig->PeripheralVisionAngleDegrees = 70.f;
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = false;
	SightConfig->SetMaxAge(5.f);

	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 2500.f;
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = false;
	HearingConfig->SetMaxAge(4.f);

	PerceptionComponent->ConfigureSense(*SightConfig);
	PerceptionComponent->ConfigureSense(*HearingConfig);
	PerceptionComponent->SetDominantSense(SightConfig->GetSenseImplementation());

	SetGenericTeamId(FGenericTeamId(DefaultTeamId));
}

bool AChallengeAIController::StartBehavior(UBehaviorTree* Tree)
{
	if (!Tree)
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: no behaviour tree to run for %s"), *GetName(), *GetNameSafe(GetPawn()));
		return false;
	}

	const bool bStarted = RunBehaviorTree(Tree);
	if (!bStarted)
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: RunBehaviorTree(%s) failed"), *GetName(), *Tree->GetName());
	}
	return bStarted;
}

void AChallengeAIController::ClearTarget()
{
	GetWorldTimerManager().ClearTimer(LoseTargetTimerHandle);
	if (UBlackboardComponent* BBComp = GetBlackboardComponent())
	{
		BBComp->ClearValue(TargetActorKey);
		BBComp->SetValueAsBool(CanSeePlayerKey, false);
	}
}

void AChallengeAIController::ClearNoise()
{
	if (UBlackboardComponent* BBComp = GetBlackboardComponent())
	{
		BBComp->SetValueAsBool(HasNoiseKey, false);
		BBComp->ClearValue(NoiseLocationKey);
	}
}

void AChallengeAIController::MarkDead()
{
	bDead = true;
	GetWorldTimerManager().ClearTimer(ValidateTargetTimerHandle);
	if (PerceptionComponent)
	{
		PerceptionComponent->SetSenseEnabled(UAISense_Sight::StaticClass(), false);
		PerceptionComponent->SetSenseEnabled(UAISense_Hearing::StaticClass(), false);
	}
	if (UBrainComponent* Brain = GetBrainComponent())
	{
		Brain->StopLogic(TEXT("dead"));
	}
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);
	ClearTarget();
	ClearNoise();
	if (UBlackboardComponent* BBComp = GetBlackboardComponent())
	{
		BBComp->SetValueAsName(StateKey, DeadStateValue);
	}
	UE_LOG(LogChallenge, Log, TEXT("%s: behaviour stopped (dead) for %s"), *GetName(), *GetNameSafe(GetPawn()));
}

AActor* AChallengeAIController::GetTargetActor() const
{
	const UBlackboardComponent* BBComp = GetBlackboardComponent();
	return BBComp ? Cast<AActor>(BBComp->GetValueAsObject(TargetActorKey)) : nullptr;
}

bool AChallengeAIController::CanSeeTarget() const
{
	const UBlackboardComponent* BBComp = GetBlackboardComponent();
	return BBComp && BBComp->GetValueAsBool(CanSeePlayerKey);
}

bool AChallengeAIController::HasNoise() const
{
	const UBlackboardComponent* BBComp = GetBlackboardComponent();
	return BBComp && BBComp->GetValueAsBool(HasNoiseKey);
}

void AChallengeAIController::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (PerceptionComponent)
	{
		PerceptionComponent->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &AChallengeAIController::HandleTargetPerceptionUpdated);
	}
}

void AChallengeAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// The pawn's team wins (AChallengeEnemyCharacter carries one); DefaultTeamId covers plain pawns.
	const IGenericTeamAgentInterface* PawnTeam = Cast<IGenericTeamAgentInterface>(InPawn);
	SetGenericTeamId(PawnTeam ? PawnTeam->GetGenericTeamId() : FGenericTeamId(DefaultTeamId));

	const AChallengeEnemyCharacter* Enemy = Cast<AChallengeEnemyCharacter>(InPawn);
	UBehaviorTree* Tree = (Enemy && Enemy->BehaviorTree) ? Enemy->BehaviorTree.Get() : BehaviorTree.Get();
	const bool bRunning = StartBehavior(Tree);

	if (ValidateTargetInterval > 0.f)
	{
		GetWorldTimerManager().SetTimer(ValidateTargetTimerHandle, this, &AChallengeAIController::ValidateTarget, ValidateTargetInterval, true);
	}

	UE_LOG(LogChallenge, Log, TEXT("ChallengeAIController %s possessed %s (team %d), running %s"),
		*GetName(), *GetNameSafe(InPawn), GetGenericTeamId().GetId(), (bRunning && Tree) ? *Tree->GetName() : TEXT("nothing"));
}

void AChallengeAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ValidateTargetTimerHandle);
	GetWorldTimerManager().ClearTimer(LoseTargetTimerHandle);
	Super::OnUnPossess();
}

void AChallengeAIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (bDead || !Actor || Actor == GetPawn() || !IsHostile(Actor))
	{
		return;
	}

	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
	{
		HandleSight(Actor, Stimulus);
	}
	else if (Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>())
	{
		HandleHearing(Actor, Stimulus);
	}
}

bool AChallengeAIController::IsHostile(const AActor* Actor) const
{
	// The default attitude solver calls every other team id hostile, so the team-less player counts as hostile too.
	return Actor && FGenericTeamId::GetAttitude(this, Actor) != ETeamAttitude::Friendly;
}

void AChallengeAIController::HandleSight(AActor* Actor, const FAIStimulus& Stimulus)
{
	UBlackboardComponent* BBComp = GetBlackboardComponent();
	if (!BBComp)
	{
		return;
	}

	const FVector& Location = Stimulus.StimulusLocation;
	if (Stimulus.WasSuccessfullySensed())
	{
		GetWorldTimerManager().ClearTimer(LoseTargetTimerHandle);
		BBComp->SetValueAsObject(TargetActorKey, Actor);
		BBComp->SetValueAsBool(CanSeePlayerKey, true);
		BBComp->SetValueAsVector(LastKnownLocationKey, Location);
		UE_LOG(LogChallenge, Log, TEXT("%s sees %s at (%.0f, %.0f, %.0f)"), *GetName(), *Actor->GetName(), Location.X, Location.Y, Location.Z);
		return;
	}

	BBComp->SetValueAsBool(CanSeePlayerKey, false);
	BBComp->SetValueAsVector(LastKnownLocationKey, Location);
	if (LoseTargetDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(LoseTargetTimerHandle, this, &AChallengeAIController::ClearTarget, LoseTargetDelay, false);
	}
	else
	{
		ClearTarget();
	}
	UE_LOG(LogChallenge, Log, TEXT("%s lost sight of %s at (%.0f, %.0f, %.0f)"), *GetName(), *Actor->GetName(), Location.X, Location.Y, Location.Z);
}

void AChallengeAIController::HandleHearing(AActor* Actor, const FAIStimulus& Stimulus)
{
	UBlackboardComponent* BBComp = GetBlackboardComponent();
	if (!BBComp || !Stimulus.WasSuccessfullySensed())
	{
		return;
	}

	const FVector& Location = Stimulus.StimulusLocation;
	BBComp->SetValueAsVector(NoiseLocationKey, Location);
	BBComp->SetValueAsBool(HasNoiseKey, true);
	UE_LOG(LogChallenge, Log, TEXT("%s heard tag %s from %s at (%.0f, %.0f, %.0f)"),
		*GetName(), *Stimulus.Tag.ToString(), *Actor->GetName(), Location.X, Location.Y, Location.Z);
}

void AChallengeAIController::ValidateTarget()
{
	UBlackboardComponent* BBComp = GetBlackboardComponent();
	if (!BBComp)
	{
		return;
	}

	// The Object key holds a weak reference: a destroyed target reads back as null while bCanSeePlayer stays true.
	AActor* Target = Cast<AActor>(BBComp->GetValueAsObject(TargetActorKey));
	if (!Target)
	{
		if (BBComp->GetValueAsBool(CanSeePlayerKey))
		{
			UE_LOG(LogChallenge, Log, TEXT("%s forgot its target (gone)"), *GetName());
			ClearTarget();
		}
		return;
	}

	const bool bGone = !IsValid(Target) || Target->IsActorBeingDestroyed();
	const AChallengeCharacterBase* TargetCharacter = Cast<AChallengeCharacterBase>(Target);
	const bool bTargetDead = TargetCharacter && TargetCharacter->IsDead();
	if (bGone || bTargetDead)
	{
		UE_LOG(LogChallenge, Log, TEXT("%s forgot %s (%s)"), *GetName(), *GetNameSafe(Target), bGone ? TEXT("gone") : TEXT("dead"));
		ClearTarget();
	}
}
