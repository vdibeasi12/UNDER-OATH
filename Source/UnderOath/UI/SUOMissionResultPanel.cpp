#include "UI/SUOMissionResultPanel.h"
#include "Framework/SlateDelegates.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Player/UOPlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor ResultBackdropColor(0.01f, 0.015f, 0.03f, 0.9f);
	const FLinearColor ResultPanelColor(0.05f, 0.07f, 0.1f, 1.0f);
	const FLinearColor ResultAccentColor(0.83f, 0.66f, 0.26f, 1.0f);
	const FLinearColor ResultTextColor(0.93f, 0.94f, 0.96f, 1.0f);
	const FLinearColor ResultMutedColor(0.6f, 0.63f, 0.68f, 1.0f);
	const FLinearColor ResultGoodColor(0.45f, 0.8f, 0.5f, 1.0f);
	const FLinearColor ResultBadColor(0.85f, 0.4f, 0.35f, 1.0f);
	const FLinearColor ResultButtonColor(0.1f, 0.13f, 0.18f, 1.0f);

	TSharedRef<STextBlock> ResultMakeText(const FText& Text, const FName Typeface, int32 Size, const FLinearColor& Color)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCoreStyle::GetDefaultFontStyle(Typeface, Size))
			.ColorAndOpacity(Color)
			.WrapTextAt(520.0f);
	}
}

void SUOMissionResultPanel::Construct(const FArguments& InArgs)
{
	OwnerController = InArgs._OwnerController;

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");

	ChildSlot
	[
		SNew(SOverlay)

		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(ResultBackdropColor)
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(640.0f)
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(ResultPanelColor)
				.Padding(FMargin(36.0f, 28.0f))
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot().AutoHeight()
					[
						SAssignNew(HeaderText, STextBlock)
						.Text(FText::FromString(TEXT("MISSION COMPLETE")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
						.ColorAndOpacity(ResultAccentColor)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 16.0f))
					[
						SAssignNew(TitleText, STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
						.ColorAndOpacity(ResultTextColor)
						.WrapTextAt(560.0f)
					]

					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.0f, 0.0f, 20.0f, 0.0f))
						[
							SAssignNew(GradeText, STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 64))
							.ColorAndOpacity(ResultAccentColor)
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SAssignNew(ScoreText, STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
							.ColorAndOpacity(ResultMutedColor)
							.WrapTextAt(420.0f)
						]
					]

					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 16.0f, 0.0f, 0.0f))
					[
						SAssignNew(LineBox, SVerticalBox)
					]

					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(FMargin(0.0f, 22.0f, 0.0f, 0.0f))
					[
						SNew(SButton)
						.ContentPadding(FMargin(22.0f, 10.0f))
						.ButtonColorAndOpacity(ResultButtonColor)
						.OnClicked(FOnClicked::CreateSP(this, &SUOMissionResultPanel::OnContinueClicked))
						[
							ResultMakeText(FText::FromString(TEXT("CONTINUE   [Enter / A]")), TEXT("Bold"), 13, ResultTextColor)
						]
					]
				]
			]
		]
	];
}

void SUOMissionResultPanel::SetEnding(const FUOEndingView& View)
{
	if (HeaderText.IsValid())
	{
		HeaderText->SetText(FText::FromString(FString::Printf(TEXT("THE END   -   DETECTIVE %s"), *View.DetectiveName.ToUpper())));
	}
	if (TitleText.IsValid())
	{
		TitleText->SetText(View.Title);
	}
	if (GradeText.IsValid())
	{
		GradeText->SetText(FText::FromString(View.CareerGrade));
	}
	if (ScoreText.IsValid())
	{
		ScoreText->SetText(FText::Format(FText::FromString(TEXT("Career rating\n{0}")), View.Outcome));
	}
	if (!LineBox.IsValid())
	{
		return;
	}

	LineBox->ClearChildren();

	LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
	[
		ResultMakeText(View.Text, TEXT("Regular"), 13, ResultTextColor)
	];

	LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 4.0f))
	[
		ResultMakeText(FText::FromString(TEXT("SERVICE RECORD")), TEXT("Bold"), 11, ResultAccentColor)
	];
	for (const FText& Line : View.Stats)
	{
		LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 1.0f))
		[
			ResultMakeText(Line, TEXT("Regular"), 12, ResultMutedColor)
		];
	}

	if (View.Commendations.Num() > 0)
	{
		LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 12.0f, 0.0f, 4.0f))
		[
			ResultMakeText(FText::FromString(TEXT("TO YOUR CREDIT")), TEXT("Bold"), 11, ResultAccentColor)
		];
		for (const FText& Line : View.Commendations)
		{
			LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 1.0f))
			[
				ResultMakeText(Line, TEXT("Regular"), 12, ResultGoodColor)
			];
		}
	}

	if (View.Marks.Num() > 0)
	{
		LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 12.0f, 0.0f, 4.0f))
		[
			ResultMakeText(FText::FromString(TEXT("ON YOUR FILE")), TEXT("Bold"), 11, ResultAccentColor)
		];
		for (const FText& Line : View.Marks)
		{
			LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 1.0f))
			[
				ResultMakeText(Line, TEXT("Regular"), 12, ResultBadColor)
			];
		}
	}
}

void SUOMissionResultPanel::SetResult(const FUOMissionResultView& View)
{
	if (HeaderText.IsValid())
	{
		HeaderText->SetText(FText::FromString(TEXT("MISSION COMPLETE")));
	}
	if (TitleText.IsValid())
	{
		TitleText->SetText(View.Title);
	}
	if (GradeText.IsValid())
	{
		GradeText->SetText(FText::FromString(View.Grade));
	}
	if (ScoreText.IsValid())
	{
		ScoreText->SetText(FText::Format(
			FText::FromString(TEXT("Performance rating\n{0} of {1} points")),
			FText::AsNumber(View.Earned),
			FText::AsNumber(View.Total)));
	}
	if (!LineBox.IsValid())
	{
		return;
	}

	LineBox->ClearChildren();

	LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
	[
		ResultMakeText(FText::FromString(TEXT("PERFORMANCE")), TEXT("Bold"), 11, ResultAccentColor)
	];

	for (const FUOResultLineView& Line : View.Performance)
	{
		const FText PointsText = FText::Format(
			FText::FromString(TEXT("{0} / {1}")),
			FText::AsNumber(Line.bEarned ? Line.Points : 0),
			FText::AsNumber(Line.Points));

		LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				ResultMakeText(Line.Label, TEXT("Regular"), 13, Line.bEarned ? ResultTextColor : ResultMutedColor)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				ResultMakeText(PointsText, TEXT("Bold"), 13, Line.bEarned ? ResultGoodColor : ResultBadColor)
			]
		];
	}

	LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 16.0f, 0.0f, 6.0f))
	[
		ResultMakeText(FText::FromString(TEXT("CONDUCT REVIEW  (does not change the rating)")), TEXT("Bold"), 11, ResultAccentColor)
	];

	if (View.ConductFlags.Num() == 0)
	{
		LineBox->AddSlot().AutoHeight()
		[
			ResultMakeText(FText::FromString(TEXT("Nothing on file.")), TEXT("Regular"), 13, ResultGoodColor)
		];
	}
	for (const FText& Flag : View.ConductFlags)
	{
		LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 2.0f))
		[
			ResultMakeText(Flag, TEXT("Regular"), 13, ResultBadColor)
		];
	}

	LineBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 16.0f, 0.0f, 0.0f))
	[
		ResultMakeText(
			FText::FromString(View.bSaved ? TEXT("Progress saved.") : TEXT("Autosave failed. Save from the pause menu.")),
			TEXT("Italic"), 11, ResultMutedColor)
	];
}

FReply SUOMissionResultPanel::OnContinueClicked()
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->CloseMissionResult();
	}
	return FReply::Handled();
}

FReply SUOMissionResultPanel::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (!InKeyEvent.IsRepeat() && (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::E || Key == EKeys::Escape
		|| Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Gamepad_FaceButton_Right))
	{
		return OnContinueClicked();
	}
	return FReply::Unhandled();
}
