// Challenge — game instance: owns nothing yet, guarantees GAS global data is initialised.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "ChallengeGameInstance.generated.h"

UCLASS()
class CHALLENGE_API UChallengeGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
};
