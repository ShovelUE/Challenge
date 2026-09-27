#include "Characters/ChallengeCharacterBase.h"

#include "Challenge.h"
#include "ChallengeGameplayTags.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GAS/ChallengeAbilitySystemComponent.h"
#include "GAS/ChallengeAttributeSet.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "GenericTeamAgentInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

AChallengeCharacterBase::AChallengeCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystemComponent = CreateDefaultSubobject<UChallengeAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<UChallengeAttributeSet>(TEXT("AttributeSet"));
}

UAbilitySystemComponent* AChallengeCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AChallengeCharacterBase::ApplyHealth(float Delta)
{
	if (!AbilitySystemComponent || (bDead && Delta <= 0.f))
	{
		return;
	}
	AbilitySystemComponent->ApplyModToAttribute(UChallengeAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, Delta);
}

float AChallengeCharacterBase::GetHealth() const
{
	return AttributeSet ? AttributeSet->GetHealth() : 0.f;
}

float AChallengeCharacterBase::GetMaxHealth() const
{
	return AttributeSet ? AttributeSet->GetMaxHealth() : 0.f;
}

int32 AChallengeCharacterBase::PerformMeleeSweep(float Range, float Radius, float Damage, TSubclassOf<UGameplayEffect> DamageEffect)
{
	UWorld* World = GetWorld();
	if (!World || bDead)
	{
		return 0;
	}

	const FVector Start = GetActorLocation();
	const FVector End = Start + GetActorForwardVector() * FMath::Max(Range, 1.f);
	const FCollisionQueryParams Params(TEXT("ChallengeMeleeSweep"), false, this);

	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, Start, End, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(FMath::Max(Radius, 1.f)), Params);

	// Day 13: a valid team never hits its own members (bandit <-> bandit); NoTeam (the player) hits everyone.
	const FGenericTeamId MyTeam = FGenericTeamId::GetTeamIdentifier(this);
	TSet<AChallengeCharacterBase*> Victims;
	TSet<AChallengeCharacterBase*> Friendlies;
	for (const FHitResult& Hit : Hits)
	{
		AChallengeCharacterBase* Victim = Cast<AChallengeCharacterBase>(Hit.GetActor());
		if (!Victim || Victim == this || Victim->IsDead())
		{
			continue;
		}
		if (MyTeam != FGenericTeamId::NoTeam && FGenericTeamId::GetTeamIdentifier(Victim) == MyTeam)
		{
			Friendlies.Add(Victim);
			continue;
		}
		Victims.Add(Victim);
	}

	for (AChallengeCharacterBase* Victim : Victims)
	{
		bool bApplied = false;
		if (DamageEffect && AbilitySystemComponent && Victim->AbilitySystemComponent)
		{
			FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
			Context.AddInstigator(this, this);
			Context.AddSourceObject(this);
			const FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(DamageEffect, 1.f, Context);
			if (Spec.IsValid())
			{
				AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*Spec.Data, Victim->AbilitySystemComponent);
				bApplied = true;
			}
		}
		if (!bApplied)
		{
			Victim->ApplyHealth(-FMath::Abs(Damage));
		}
	}

	// Attached to the root so Shovel's sound → perception binding sees an owning actor (Day 9).
	if (AttackSound)
	{
		UGameplayStatics::SpawnSoundAttached(AttackSound, GetRootComponent());
	}

	// Attack noise for AI hearing (Day 9 perception, Day 11 investigate branch).
	MakeNoise(1.f, this, Start, 2500.f, TEXT("Attack"));
	UAISense_Hearing::ReportNoiseEvent(this, Start, 1.f, this, 2500.f, TEXT("Attack"));

	UE_LOG(LogChallenge, Log, TEXT("%s melee sweep: %d victim(s), %d friendly skipped"), *GetName(), Victims.Num(), Friendlies.Num());
	return Victims.Num();
}

void AChallengeCharacterBase::BeginPlay()
{
	Super::BeginPlay();
	InitializeAbilitySystem();
	GetWorldTimerManager().SetTimer(FootstepTimerHandle, this, &AChallengeCharacterBase::FootstepTick, 0.4f, true);
}

void AChallengeCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitializeAbilitySystem();
}

void AChallengeCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(FootstepTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void AChallengeCharacterBase::OnDeath_Implementation()
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddLooseGameplayTag(ChallengeTags::State_Dead.GetTag());
	}
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetWorldTimerManager().ClearTimer(FootstepTimerHandle);

	UE_LOG(LogChallenge, Log, TEXT("%s died"), *GetName());
	OnDied.Broadcast(this);

	// Player respawn: AChallengePlayerCharacter::OnDeath_Implementation -> AChallengeGameMode::RespawnPlayer (Day 6); enemies stay dead.
}

void AChallengeCharacterBase::InitializeAbilitySystem()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	if (bAbilitySystemInitialized)
	{
		return;
	}
	bAbilitySystemInitialized = true;

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UChallengeAttributeSet::GetHealthAttribute())
		.AddUObject(this, &AChallengeCharacterBase::HandleHealthChanged);
	AbilitySystemComponent->GrantStartup();
}

void AChallengeCharacterBase::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	if (Data.NewValue <= 0.f && !bDead)
	{
		bDead = true;
		OnDeath();
	}
}

void AChallengeCharacterBase::FootstepTick()
{
	if (bDead || GetVelocity().Size2D() < 10.f || GetCharacterMovement()->IsFalling())
	{
		return;
	}

	const FVector Location = GetActorLocation();
	MakeNoise(FootstepLoudness, this, Location, FootstepMaxRange, TEXT("Footstep"));
	UAISense_Hearing::ReportNoiseEvent(this, Location, FootstepLoudness, this, FootstepMaxRange, TEXT("Footstep"));
}
