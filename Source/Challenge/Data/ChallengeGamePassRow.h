// Challenge — one row of DT_GamePass (Day 6): the 14-day board mirrored into the game so the in-game Game Pass
// board (UChallengeGamePassBoardWidget) renders it and the Day 10 toolset / Day 13 polish can update it.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ChallengeGamePassRow.generated.h"

UENUM(BlueprintType)
enum class EChallengeDayStatus : uint8
{
	Locked		UMETA(DisplayName = "Locked"),
	InProgress	UMETA(DisplayName = "In progress"),
	Done		UMETA(DisplayName = "Done"),
	Blocked		UMETA(DisplayName = "Blocked")
};

USTRUCT(BlueprintType)
struct CHALLENGE_API FChallengeGamePassRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Calendar day 1..14. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game Pass")
	int32 Day = 0;

	/** Calendar date as printed on the board, e.g. "Thu 09-10". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game Pass")
	FString Date;

	/** The X post of that day. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game Pass")
	FString Post;

	/** What the game gains that day. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game Pass")
	FString BuildGoal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game Pass")
	EChallengeDayStatus Status = EChallengeDayStatus::Locked;

	/** PlayerStart tag the day ends at (challenge.StartTag). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game Pass")
	FName PlayerStartTag;
};
