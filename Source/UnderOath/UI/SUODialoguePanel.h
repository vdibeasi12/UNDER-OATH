#pragma once

#include "CoreMinimal.h"
#include "Input/Reply.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class AUOPlayerController;
class STextBlock;
class SVerticalBox;

/**
 * Conversation box: speaker, line, and a numbered list of responses.
 * Responses can be clicked or picked with the number keys. When there is
 * only one response, Enter, Space and E also pick it.
 */
class SUODialoguePanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SUODialoguePanel) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AUOPlayerController>, OwnerController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetView(const FText& Speaker, const FText& Body, const TArray<FText>& Responses);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	FReply OnResponseClicked(int32 Index);

	TWeakObjectPtr<AUOPlayerController> OwnerController;
	TSharedPtr<STextBlock> SpeakerText;
	TSharedPtr<STextBlock> BodyText;
	TSharedPtr<SVerticalBox> ResponseBox;
	int32 ResponseCount = 0;
};
