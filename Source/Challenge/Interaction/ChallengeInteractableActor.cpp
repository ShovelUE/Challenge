#include "Interaction/ChallengeInteractableActor.h"

#include "Challenge.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

AChallengeInteractableActor::AChallengeInteractableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(Mesh);
	InteractionSphere->InitSphereRadius(250.f);
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractionSphere->SetGenerateOverlapEvents(true);

	Prompt = NSLOCTEXT("Challenge", "InteractPrompt", "Interact");
}

void AChallengeInteractableActor::Interact_Implementation(AActor* InstigatorActor)
{
	UE_LOG(LogChallenge, Log, TEXT("%s: interacted by %s"), *GetName(), *GetNameSafe(InstigatorActor));
	OnInteracted.Broadcast(InstigatorActor);
	ReceiveInteracted(InstigatorActor);
}

FText AChallengeInteractableActor::GetInteractPrompt_Implementation()
{
	return Prompt;
}
