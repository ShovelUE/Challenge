#include "UI/ChallengeGamePassBoardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Challenge.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Styling/CoreStyle.h"

void UChallengeGamePassBoardWidget::Rebuild()
{
	RowCount = 0;
	if (!RowsBox)
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: no RowsBox widget is bound; nothing to fill"), *GetName());
		return;
	}
	RowsBox->ClearChildren();

	if (!GamePassTable)
	{
		UE_LOG(LogChallenge, Warning, TEXT("%s: GamePassTable is not set"), *GetName());
		return;
	}

	TArray<FChallengeGamePassRow*> Rows;
	GamePassTable->GetAllRows<FChallengeGamePassRow>(TEXT("ChallengeGamePassBoard"), Rows);
	Rows.Sort([](const FChallengeGamePassRow& A, const FChallengeGamePassRow& B) { return A.Day < B.Day; });

	const FLinearColor TextColor(0.9f, 0.9f, 0.9f);
	for (const FChallengeGamePassRow* Row : Rows)
	{
		if (!Row)
		{
			continue;
		}

		UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		MakeCell(FString::Printf(TEXT("Day %02d"), Row->Day), 90.f, TextColor, Line);
		MakeCell(Row->Date, 130.f, TextColor, Line);
		MakeCell(Row->BuildGoal, 0.f, TextColor, Line);
		MakeCell(StatusText(Row->Status), 110.f, StatusColor(Row->Status), Line);

		if (UVerticalBoxSlot* LineSlot = RowsBox->AddChildToVerticalBox(Line))
		{
			LineSlot->SetPadding(FMargin(0.f, 2.f));
		}
		++RowCount;
	}

	UE_LOG(LogChallenge, Log, TEXT("GamePassBoard built: %d rows"), RowCount);
}

void UChallengeGamePassBoardWidget::NativeConstruct()
{
	Super::NativeConstruct();
	Rebuild();
}

UTextBlock* UChallengeGamePassBoardWidget::MakeCell(const FString& Text, float Width, const FLinearColor& Color, UHorizontalBox* Row)
{
	UTextBlock* Cell = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Cell->SetText(FText::FromString(Text));
	Cell->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", RowFontSize));
	Cell->SetColorAndOpacity(FSlateColor(Color));
	Cell->SetAutoWrapText(true);

	UWidget* Content = Cell;
	if (Width > 0.f)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(Width);
		Box->AddChild(Cell);
		Content = Box;
	}

	if (UHorizontalBoxSlot* CellSlot = Row->AddChildToHorizontalBox(Content))
	{
		CellSlot->SetPadding(FMargin(6.f, 0.f));
		CellSlot->SetVerticalAlignment(VAlign_Center);
		if (Width <= 0.f)
		{
			CellSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	}
	return Cell;
}

FString UChallengeGamePassBoardWidget::StatusText(EChallengeDayStatus Status)
{
	switch (Status)
	{
	case EChallengeDayStatus::Done:			return TEXT("DONE");
	case EChallengeDayStatus::InProgress:	return TEXT("NOW");
	case EChallengeDayStatus::Blocked:		return TEXT("BLOCKED");
	case EChallengeDayStatus::Locked:
	default:								return TEXT("LOCKED");
	}
}

FLinearColor UChallengeGamePassBoardWidget::StatusColor(EChallengeDayStatus Status)
{
	switch (Status)
	{
	case EChallengeDayStatus::Done:			return FLinearColor(0.35f, 0.9f, 0.4f);
	case EChallengeDayStatus::InProgress:	return FLinearColor(1.f, 0.75f, 0.2f);
	case EChallengeDayStatus::Blocked:		return FLinearColor(1.f, 0.3f, 0.3f);
	case EChallengeDayStatus::Locked:
	default:								return FLinearColor(0.55f, 0.55f, 0.6f);
	}
}
