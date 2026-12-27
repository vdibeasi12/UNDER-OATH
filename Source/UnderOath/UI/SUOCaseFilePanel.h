#pragma once

#include "CoreMinimal.h"
#include "Input/Reply.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class AUOPlayerController;
class SVerticalBox;

/** What the case file screen shows for one piece of collected evidence. */
struct FUOEvidenceView
{
	FText Name;
	FText Description;
};

/** What the case file screen shows for one case. */
struct FUOCaseView
{
	FText Title;
	FText Summary;
	int32 TotalEvidence = 0;
	TArray<FUOEvidenceView> Collected;
};

/** One line of the service record, for example "Police Integrity" / 55. */
struct FUOStatView
{
	FText Label;
	int32 Value = 0;
};

/** One known criminal organization on the intelligence list. */
struct FUOOrgView
{
	FText Name;
	FText Kind;
	FText Leader;
	FText Business;
	FText Territory;
	int32 Trust = 0;
};

/**
 * The detective's terminal: open cases with collected evidence on the left,
 * the service record (the eight reputation values) on the right.
 * Close with the button, Esc, Tab or E.
 */
class SUOCaseFilePanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SUOCaseFilePanel) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AUOPlayerController>, OwnerController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetContent(const TArray<FUOCaseView>& Cases, const TArray<FUOStatView>& Stats, const TArray<FUOOrgView>& Organizations, int32 DecisionCount);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	FReply OnCloseClicked();

	TWeakObjectPtr<AUOPlayerController> OwnerController;
	TSharedPtr<SVerticalBox> CaseBox;
	TSharedPtr<SVerticalBox> RecordBox;
};
