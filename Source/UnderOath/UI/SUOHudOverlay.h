#pragma once

#include "CoreMinimal.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class APlayerController;
class STextBlock;
class SBorder;

/** In-game overlay: current objective, interaction prompt, message box, reticle. */
class SUOHudOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SUOHudOverlay) {}
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, OwnerController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	void SetObjective(const FText& Text);
	void SetPrompt(const FText& Text);
	void ShowMessage(const FText& Title, const FText& Body);
	void HideMessage();

private:
	TWeakObjectPtr<APlayerController> OwnerController;
	TSharedPtr<STextBlock> CompassRibbonText;
	TSharedPtr<STextBlock> CompassMarkerText;
	TSharedPtr<STextBlock> CompassTargetText;
	TSharedPtr<STextBlock> CombatStatusText;
	TSharedPtr<STextBlock> CoverText;
	TSharedPtr<STextBlock> CashText;
	int32 CashShown = -1;
	/** For the "under fire" warning: health last frame, and how long the warning stays up. */
	float HealthLastFrame = -1.0f;
	float UnderFireFor = 0.0f;
	TSharedPtr<STextBlock> AimMarkText;
	TSharedPtr<STextBlock> ObjectiveText;
	TSharedPtr<STextBlock> PromptText;
	TSharedPtr<STextBlock> MessageTitleText;
	TSharedPtr<STextBlock> MessageBodyText;
	TSharedPtr<SBorder> PromptPanel;
	TSharedPtr<SBorder> MessagePanel;
};
