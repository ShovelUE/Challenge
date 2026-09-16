#include "UI/ChallengePromptWidget.h"

#include "Components/TextBlock.h"

void UChallengePromptWidget::SetPromptText(const FText& InText)
{
	++UpdateCount;
	CurrentText = InText;

	if (PromptText)
	{
		PromptText->SetText(FText::Format(NSLOCTEXT("Challenge", "PromptFormat", "[E] {0}"), InText));
	}
}
