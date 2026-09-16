#include "Interaction/ChallengeGamePassBoardActor.h"

#include "Challenge.h"
#include "Core/ChallengePlayerController.h"
#include "GameFramework/Pawn.h"

AChallengeGamePassBoardActor::AChallengeGamePassBoardActor()
{
	Prompt = NSLOCTEXT("Challenge", "GamePassBoardPrompt", "Read the Game Pass board");
}

void AChallengeGamePassBoardActor::Interact_Implementation(AActor* InstigatorActor)
{
	Super::Interact_Implementation(InstigatorActor);

	const APawn* Pawn = Cast<APawn>(InstigatorActor);
	AChallengePlayerController* PlayerController = Pawn ? Cast<AChallengePlayerController>(Pawn->GetController()) : nullptr;
	if (PlayerController)
	{
		PlayerController->ToggleGamePassBoard();
	}
	else
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: %s has no AChallengePlayerController; the board stays closed"), *GetName(), *GetNameSafe(InstigatorActor));
	}
}
