#include "Interaction/ChallengeCheckpoint.h"

#include "Challenge.h"
#include "Components/PointLightComponent.h"
#include "Core/ChallengeGameMode.h"
#include "Engine/World.h"

AChallengeCheckpoint::AChallengeCheckpoint()
{
	Prompt = NSLOCTEXT("Challenge", "CheckpointPrompt", "Rest here (checkpoint)");

	Beacon = CreateDefaultSubobject<UPointLightComponent>(TEXT("Beacon"));
	Beacon->SetupAttachment(Mesh);
	Beacon->SetRelativeLocation(FVector(0.f, 0.f, 160.f));
	Beacon->SetIntensity(IdleIntensity);
	Beacon->SetAttenuationRadius(800.f);
	Beacon->SetLightColor(IdleColor);
	Beacon->SetCastShadows(false);
}

void AChallengeCheckpoint::Interact_Implementation(AActor* InstigatorActor)
{
	AChallengeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AChallengeGameMode>() : nullptr;
	if (GameMode)
	{
		GameMode->SetActiveCheckpoint(CheckpointTag, InstigatorActor);
		UE_LOG(LogChallenge, Log, TEXT("Checkpoint activated: %s (by %s)"), *CheckpointTag.ToString(), *GetNameSafe(InstigatorActor));
	}
	else
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: no AChallengeGameMode; checkpoint %s not activated"), *GetName(), *CheckpointTag.ToString());
	}

	Super::Interact_Implementation(InstigatorActor);
}

void AChallengeCheckpoint::BeginPlay()
{
	Super::BeginPlay();

	if (AChallengeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AChallengeGameMode>() : nullptr)
	{
		GameMode->OnCheckpointChanged.AddDynamic(this, &AChallengeCheckpoint::HandleCheckpointChanged);
		HandleCheckpointChanged(GameMode->GetActiveCheckpointTag());
	}
	else
	{
		ApplyBeaconState();
	}
}

void AChallengeCheckpoint::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AChallengeGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AChallengeGameMode>() : nullptr)
	{
		GameMode->OnCheckpointChanged.RemoveDynamic(this, &AChallengeCheckpoint::HandleCheckpointChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void AChallengeCheckpoint::HandleCheckpointChanged(FName NewCheckpointTag)
{
	bActive = !NewCheckpointTag.IsNone() && NewCheckpointTag == CheckpointTag;
	ApplyBeaconState();
}

void AChallengeCheckpoint::ApplyBeaconState()
{
	if (!Beacon)
	{
		return;
	}
	Beacon->SetLightColor(bActive ? ActiveColor : IdleColor);
	Beacon->SetIntensity(bActive ? ActiveIntensity : IdleIntensity);
}
