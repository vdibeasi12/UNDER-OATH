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

/** Everything the ending screen shows. */
struct FUOEndingView
{
	FText Title;
	FText Outcome;
	FText Text;
	FString DetectiveName;
	FString CareerGrade;
	TArray<FText> Stats;
	TArray<FText> Commendations;
	TArray<FText> Marks;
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

	/** Turns the same panel into the ending screen: the ending, then the career behind it. */
	void SetEnding(const FUOEndingView& View);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	FReply OnContinueClicked();

	TWeakObjectPtr<AUOPlayerController> OwnerController;
	TSharedPtr<STextBlock> HeaderText;
	TSharedPtr<STextBlock> TitleText;
	TSharedPtr<STextBlock> GradeText;
	TSharedPtr<STextBlock> ScoreText;
	TSharedPtr<SVerticalBox> LineBox;
};
