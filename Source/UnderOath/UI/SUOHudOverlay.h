#pragma once

#include "CoreMinimal.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class STextBlock;
class SBorder;

/** In-game overlay: current objective, interaction prompt, message box, reticle. */
class SUOHudOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SUOHudOverlay) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetObjective(const FText& Text);
	void SetPrompt(const FText& Text);
	void ShowMessage(const FText& Title, const FText& Body);
	void HideMessage();

private:
	TSharedPtr<STextBlock> ObjectiveText;
	TSharedPtr<STextBlock> PromptText;
	TSharedPtr<STextBlock> MessageTitleText;
	TSharedPtr<STextBlock> MessageBodyText;
	TSharedPtr<SBorder> PromptPanel;
	TSharedPtr<SBorder> MessagePanel;
};
