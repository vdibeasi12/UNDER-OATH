#include "UI/SUOHudOverlay.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor HudPanelColor(0.0f, 0.0f, 0.0f, 0.6f);
	const FLinearColor HudAccentColor(0.83f, 0.66f, 0.26f, 1.0f);
	const FLinearColor HudTextColor(0.93f, 0.94f, 0.96f, 1.0f);
}

void SUOHudOverlay::Construct(const FArguments& InArgs)
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");

	SetVisibility(EVisibility::HitTestInvisible);

	ChildSlot
	[
		SNew(SOverlay)

		// Objective, top left.
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(32.0f, 32.0f, 0.0f, 0.0f))
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(HudPanelColor)
			.Padding(FMargin(16.0f, 10.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("CURRENT OBJECTIVE")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					.ColorAndOpacity(HudAccentColor)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 4.0f, 0.0f, 0.0f))
				[
					SAssignNew(ObjectiveText, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
					.ColorAndOpacity(HudTextColor)
					.WrapTextAt(520.0f)
				]
			]
		]

		// Reticle, centre.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(4.0f)
			.HeightOverride(4.0f)
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.55f))
			]
		]

		// Message box, lower centre.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 190.0f))
		[
			SAssignNew(MessagePanel, SBorder)
			.Visibility(EVisibility::Collapsed)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(HudPanelColor)
			.Padding(FMargin(24.0f, 14.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SAssignNew(MessageTitleText, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
					.ColorAndOpacity(HudAccentColor)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
				[
					SAssignNew(MessageBodyText, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
					.ColorAndOpacity(HudTextColor)
					.WrapTextAt(760.0f)
				]
			]
		]

		// Interaction prompt, bottom centre.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 120.0f))
		[
			SAssignNew(PromptPanel, SBorder)
			.Visibility(EVisibility::Collapsed)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(HudPanelColor)
			.Padding(FMargin(18.0f, 8.0f))
			[
				SAssignNew(PromptText, STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
				.ColorAndOpacity(HudTextColor)
			]
		]
	];
}

void SUOHudOverlay::SetObjective(const FText& Text)
{
	if (ObjectiveText.IsValid())
	{
		ObjectiveText->SetText(Text);
	}
}

void SUOHudOverlay::SetPrompt(const FText& Text)
{
	if (PromptText.IsValid())
	{
		PromptText->SetText(Text);
	}
	if (PromptPanel.IsValid())
	{
		PromptPanel->SetVisibility(Text.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	}
}

void SUOHudOverlay::ShowMessage(const FText& Title, const FText& Body)
{
	if (MessageTitleText.IsValid())
	{
		MessageTitleText->SetText(Title);
		MessageTitleText->SetVisibility(Title.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	}
	if (MessageBodyText.IsValid())
	{
		MessageBodyText->SetText(Body);
	}
	if (MessagePanel.IsValid())
	{
		MessagePanel->SetVisibility(EVisibility::HitTestInvisible);
	}
}

void SUOHudOverlay::HideMessage()
{
	if (MessagePanel.IsValid())
	{
		MessagePanel->SetVisibility(EVisibility::Collapsed);
	}
}
