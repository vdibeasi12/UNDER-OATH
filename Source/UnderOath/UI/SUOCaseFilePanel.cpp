#include "UI/SUOCaseFilePanel.h"
#include "Framework/SlateDelegates.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Player/UOPlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor CaseBackdropColor(0.01f, 0.015f, 0.03f, 0.93f);
	const FLinearColor CasePanelColor(0.05f, 0.07f, 0.1f, 1.0f);
	const FLinearColor CaseAccentColor(0.83f, 0.66f, 0.26f, 1.0f);
	const FLinearColor CaseTextColor(0.93f, 0.94f, 0.96f, 1.0f);
	const FLinearColor CaseMutedColor(0.6f, 0.63f, 0.68f, 1.0f);
	const FLinearColor CaseButtonColor(0.1f, 0.13f, 0.18f, 1.0f);

	TSharedRef<STextBlock> CaseMakeText(const FText& Text, const FName Typeface, int32 Size, const FLinearColor& Color, float WrapAt)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCoreStyle::GetDefaultFontStyle(Typeface, Size))
			.ColorAndOpacity(Color)
			.WrapTextAt(WrapAt);
	}
}

void SUOCaseFilePanel::Construct(const FArguments& InArgs)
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
			.BorderBackgroundColor(CaseBackdropColor)
		]

		+ SOverlay::Slot()
		.Padding(FMargin(80.0f, 60.0f))
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				CaseMakeText(FText::FromString(TEXT("BLACKRIDGE PD  -  CASE MANAGEMENT")), TEXT("Bold"), 22, CaseTextColor, 0.0f)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.0f, 2.0f, 0.0f, 18.0f))
			[
				CaseMakeText(FText::FromString(TEXT("14th Precinct  -  Organized Crime Task Force")), TEXT("Regular"), 11, CaseAccentColor, 0.0f)
			]

			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
			[
				SNew(SHorizontalBox)

				// Cases.
				+ SHorizontalBox::Slot()
				.FillWidth(0.64f)
				.Padding(FMargin(0.0f, 0.0f, 16.0f, 0.0f))
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(CasePanelColor)
					.Padding(FMargin(22.0f, 18.0f))
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[
							SAssignNew(CaseBox, SVerticalBox)
						]
					]
				]

				// Service record.
				+ SHorizontalBox::Slot()
				.FillWidth(0.36f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(CasePanelColor)
					.Padding(FMargin(22.0f, 18.0f))
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[
							SAssignNew(RecordBox, SVerticalBox)
						]
					]
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Right)
			.Padding(FMargin(0.0f, 16.0f, 0.0f, 0.0f))
			[
				SNew(SButton)
				.ContentPadding(FMargin(22.0f, 10.0f))
				.ButtonColorAndOpacity(CaseButtonColor)
				.OnClicked(FOnClicked::CreateSP(this, &SUOCaseFilePanel::OnCloseClicked))
				[
					CaseMakeText(FText::FromString(TEXT("LOG OFF   [Esc / B]")), TEXT("Bold"), 13, CaseTextColor, 0.0f)
				]
			]
		]
	];
}

void SUOCaseFilePanel::SetContent(const TArray<FUOCaseView>& Cases, const TArray<FUOStatView>& Stats, const TArray<FUOOrgView>& Organizations, int32 DecisionCount)
{
	if (!CaseBox.IsValid() || !RecordBox.IsValid())
	{
		return;
	}

	CaseBox->ClearChildren();
	RecordBox->ClearChildren();

	CaseBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
	[
		CaseMakeText(FText::FromString(TEXT("OPEN CASES")), TEXT("Bold"), 12, CaseAccentColor, 0.0f)
	];

	if (Cases.Num() == 0)
	{
		CaseBox->AddSlot().AutoHeight()
		[
			CaseMakeText(FText::FromString(TEXT("No cases are assigned to you yet.")), TEXT("Regular"), 13, CaseMutedColor, 620.0f)
		];
	}

	for (const FUOCaseView& CaseView : Cases)
	{
		CaseBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 2.0f))
		[
			CaseMakeText(CaseView.Title, TEXT("Bold"), 17, CaseTextColor, 620.0f)
		];
		CaseBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
		[
			CaseMakeText(CaseView.Summary, TEXT("Regular"), 12, CaseMutedColor, 620.0f)
		];

		const FText Progress = FText::Format(
			FText::FromString(TEXT("Evidence logged: {0} of {1}")),
			FText::AsNumber(CaseView.Collected.Num()),
			FText::AsNumber(CaseView.TotalEvidence));
		CaseBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
		[
			CaseMakeText(Progress, TEXT("Bold"), 12, CaseAccentColor, 620.0f)
		];

		for (const FUOEvidenceView& Item : CaseView.Collected)
		{
			CaseBox->AddSlot().AutoHeight().Padding(FMargin(14.0f, 4.0f, 0.0f, 0.0f))
			[
				CaseMakeText(Item.Name, TEXT("Bold"), 13, CaseTextColor, 600.0f)
			];
			CaseBox->AddSlot().AutoHeight().Padding(FMargin(14.0f, 0.0f, 0.0f, 4.0f))
			[
				CaseMakeText(Item.Description, TEXT("Regular"), 12, CaseMutedColor, 600.0f)
			];
		}

		const int32 Missing = CaseView.TotalEvidence - CaseView.Collected.Num();
		if (Missing > 0)
		{
			const FText MissingText = FText::Format(FText::FromString(TEXT("{0} more to find at the scene.")), FText::AsNumber(Missing));
			CaseBox->AddSlot().AutoHeight().Padding(FMargin(14.0f, 6.0f, 0.0f, 12.0f))
			[
				CaseMakeText(MissingText, TEXT("Italic"), 12, CaseMutedColor, 600.0f)
			];
		}
	}

	RecordBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
	[
		CaseMakeText(FText::FromString(TEXT("SERVICE RECORD")), TEXT("Bold"), 12, CaseAccentColor, 0.0f)
	];

	for (const FUOStatView& Stat : Stats)
	{
		RecordBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				CaseMakeText(Stat.Label, TEXT("Regular"), 13, CaseTextColor, 0.0f)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				CaseMakeText(FText::AsNumber(Stat.Value), TEXT("Bold"), 13, CaseAccentColor, 0.0f)
			]
		];
	}

	const FText DecisionText = FText::Format(FText::FromString(TEXT("Decisions on record: {0}")), FText::AsNumber(DecisionCount));
	RecordBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 18.0f, 0.0f, 0.0f))
	[
		CaseMakeText(DecisionText, TEXT("Regular"), 12, CaseMutedColor, 0.0f)
	];

	RecordBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 26.0f, 0.0f, 10.0f))
	[
		CaseMakeText(FText::FromString(TEXT("ORGANIZED CRIME INTELLIGENCE")), TEXT("Bold"), 12, CaseAccentColor, 0.0f)
	];

	if (Organizations.Num() == 0)
	{
		RecordBox->AddSlot().AutoHeight()
		[
			CaseMakeText(FText::FromString(TEXT("No organizations identified yet.")), TEXT("Regular"), 12, CaseMutedColor, 340.0f)
		];
	}

	for (const FUOOrgView& Org : Organizations)
	{
		RecordBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
		[
			CaseMakeText(Org.Name, TEXT("Bold"), 14, CaseTextColor, 340.0f)
		];
		RecordBox->AddSlot().AutoHeight()
		[
			CaseMakeText(Org.Kind, TEXT("Italic"), 11, CaseMutedColor, 340.0f)
		];

		const FText Details = FText::Format(
			FText::FromString(TEXT("Leader: {0}\nBusiness: {1}\nTerritory: {2}")),
			Org.Leader, Org.Business, Org.Territory);
		RecordBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 0.0f))
		[
			CaseMakeText(Details, TEXT("Regular"), 11, CaseMutedColor, 340.0f)
		];

		const FText Standing = FText::Format(FText::FromString(TEXT("Your standing with them: {0}")), FText::AsNumber(Org.Trust));
		RecordBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 8.0f))
		[
			CaseMakeText(Standing, TEXT("Bold"), 11, CaseAccentColor, 340.0f)
		];
	}
}

FReply SUOCaseFilePanel::OnCloseClicked()
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->CloseCaseFile();
	}
	return FReply::Handled();
}

FReply SUOCaseFilePanel::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (!InKeyEvent.IsRepeat() && (Key == EKeys::Escape || Key == EKeys::Tab || Key == EKeys::E
		|| Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Gamepad_Special_Right))
	{
		return OnCloseClicked();
	}
	return FReply::Unhandled();
}
