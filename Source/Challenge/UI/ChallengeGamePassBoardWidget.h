// Challenge — native base of WBP_GamePassBoard (Day 6): fills RowsBox with one line per DT_GamePass row so the board
// always mirrors the data table (the Day 10 toolset and Day 13 polish update the table, never the widget).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/ChallengeGamePassRow.h"
#include "ChallengeGamePassBoardWidget.generated.h"

class UDataTable;
class UHorizontalBox;
class UTextBlock;
class UVerticalBox;

UCLASS()
class CHALLENGE_API UChallengeGamePassBoardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Rebuilds the rows from GamePassTable (also runs on construct). */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Game Pass")
	void Rebuild();

	UFUNCTION(BlueprintPure, Category = "Challenge|Game Pass")
	int32 GetRowCount() const { return RowCount; }

	/** DT_GamePass (row struct FChallengeGamePassRow). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Challenge|Game Pass")
	TObjectPtr<UDataTable> GamePassTable;

	UPROPERTY(EditDefaultsOnly, Category = "Challenge|Game Pass")
	int32 RowFontSize = 18;

protected:
	virtual void NativeConstruct() override;

	/** Filled natively; the spec-built WBP only provides the frame around it. */
	UPROPERTY(BlueprintReadOnly, Category = "Challenge|Game Pass", meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RowsBox;

	UPROPERTY(BlueprintReadOnly, Category = "Challenge|Game Pass", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

private:
	/** Adds one text cell to Row; Width <= 0 lets the cell fill the remaining width. */
	UTextBlock* MakeCell(const FString& Text, float Width, const FLinearColor& Color, UHorizontalBox* Row);

	static FString StatusText(EChallengeDayStatus Status);
	static FLinearColor StatusColor(EChallengeDayStatus Status);

	int32 RowCount = 0;
};
