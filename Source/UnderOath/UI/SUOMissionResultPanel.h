#pragma once

#include "CoreMinimal.h"
#include "Input/Reply.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class AUOPlayerController;
class STextBlock;
class SVerticalBox;

struct FUOResultLineView
{
	FText Label;
	int32 Points = 0;
	bool bEarned = false;
};

/** Everything the mission review screen shows. */
struct FUOMissionResultView
{
	FText Title;
	FString Grade;
	int32 Earned = 0;
	int32 Total = 0;
	TArray<FUOResultLineView> Performance;
	TArray<FText> ConductFlags;
	bool bSaved = false;
};

/**
 * Mission review: the S-F performance rating with its breakdown, and a
 * separate conduct section. Close with the button, Enter, Space or E.
 */
class SUOMissionResultPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SUOMissionResultPanel) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AUOPlayerController>, OwnerController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetResult(const FUOMissionResultView& View);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	FReply OnContinueClicked();

	TWeakObjectPtr<AUOPlayerController> OwnerController;
	TSharedPtr<STextBlock> TitleText;
	TSharedPtr<STextBlock> GradeText;
	TSharedPtr<STextBlock> ScoreText;
	TSharedPtr<SVerticalBox> LineBox;
};
