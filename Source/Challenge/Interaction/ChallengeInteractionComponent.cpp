#include "Interaction/ChallengeInteractionComponent.h"

#include "Blueprint/UserWidget.h"
#include "Challenge.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interaction/ChallengeInteractable.h"
#include "Kismet/GameplayStatics.h"
#include "UI/ChallengePromptWidget.h"

namespace
{
	UWorld* ResolvePlayWorld(UWorld* InWorld)
	{
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.WorldType == EWorldType::PIE || Context.WorldType == EWorldType::Game)
				{
					if (UWorld* World = Context.World())
					{
						return World;
					}
				}
			}
		}
		return InWorld;
	}

	/** Deterministic trigger for the prompt path without walking anywhere (Day 5 demo + smoke fallback). */
	void ShowPromptTest(UWorld* InWorld)
	{
		UWorld* World = ResolvePlayWorld(InWorld);
		const APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
		UChallengeInteractionComponent* Interaction = Pawn ? Pawn->FindComponentByClass<UChallengeInteractionComponent>() : nullptr;
		if (!Interaction)
		{
			UE_LOG(LogChallenge, Warning, TEXT("Challenge.ShowPromptTest: no player pawn with a UChallengeInteractionComponent"));
			return;
		}
		Interaction->ShowPrompt(NSLOCTEXT("Challenge", "PromptTest", "Prompt test"));
	}

	FAutoConsoleCommandWithWorld ChallengeShowPromptTest(
		TEXT("Challenge.ShowPromptTest"),
		TEXT("Shows a test prompt on the local player's UChallengeInteractionComponent."),
		FConsoleCommandWithWorldDelegate::CreateStatic(&ShowPromptTest));
}

UChallengeInteractionComponent::UChallengeInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UChallengeInteractionComponent::ShowPrompt(const FText& InPrompt)
{
	CurrentPrompt = InPrompt;
	bPromptVisible = true;
	UE_LOG(LogChallenge, Log, TEXT("%s: prompt shown: %s"), *GetNameSafe(GetOwner()), *InPrompt.ToString());

	// Day 5 fix: BeginPlay runs before possession and PromptWidgetClass may be unset - create lazily, never assume.
	if (!PromptWidget)
	{
		EnsurePromptWidget();
	}
	if (!PromptWidget)
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: PromptWidgetClass is not set; the prompt is state-only"), *GetNameSafe(GetOwner()));
		return;
	}

	PromptWidget->SetPromptText(InPrompt);
	if (!PromptWidget->IsInViewport())
	{
		PromptWidget->AddToViewport(PromptZOrder);
	}
}

void UChallengeInteractionComponent::HidePrompt()
{
	if (PromptWidget && PromptWidget->IsInViewport())
	{
		PromptWidget->RemoveFromParent();
	}

	bPromptVisible = false;
	CurrentPrompt = FText::GetEmpty();
	UE_LOG(LogChallenge, Verbose, TEXT("%s: prompt hidden"), *GetNameSafe(GetOwner()));
}

AActor* UChallengeInteractionComponent::GetFocusedInteractable() const
{
	return FocusedInteractable.Get();
}

void UChallengeInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* MyOwner = GetOwner())
	{
		MyOwner->OnActorBeginOverlap.AddDynamic(this, &UChallengeInteractionComponent::HandleOwnerBeginOverlap);
		MyOwner->OnActorEndOverlap.AddDynamic(this, &UChallengeInteractionComponent::HandleOwnerEndOverlap);
	}

	EnsurePromptWidget();
}

void UChallengeInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AActor* MyOwner = GetOwner())
	{
		MyOwner->OnActorBeginOverlap.RemoveDynamic(this, &UChallengeInteractionComponent::HandleOwnerBeginOverlap);
		MyOwner->OnActorEndOverlap.RemoveDynamic(this, &UChallengeInteractionComponent::HandleOwnerEndOverlap);
	}

	if (PromptWidget)
	{
		PromptWidget->RemoveFromParent();
		PromptWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void UChallengeInteractionComponent::HandleOwnerBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (!OtherActor || !OtherActor->Implements<UChallengeInteractable>())
	{
		return;
	}

	FocusedInteractable = OtherActor;
	ShowPrompt(IChallengeInteractable::Execute_GetInteractPrompt(OtherActor));
}

void UChallengeInteractionComponent::HandleOwnerEndOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (OtherActor && OtherActor == FocusedInteractable.Get())
	{
		FocusedInteractable = nullptr;
		HidePrompt();
	}
}

void UChallengeInteractionComponent::EnsurePromptWidget()
{
	if (PromptWidget || !PromptWidgetClass)
	{
		return;
	}

	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PlayerController = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PlayerController)
	{
		return;
	}

	PromptWidget = CreateWidget<UChallengePromptWidget>(PlayerController, PromptWidgetClass);
}
