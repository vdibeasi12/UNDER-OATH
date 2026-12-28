#include "UI/SUODialoguePanel.h"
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
	const FLinearColor DialoguePanelColor(0.01f, 0.015f, 0.03f, 0.88f);
	const FLinearColor DialogueAccentColor(0.83f, 0.66f, 0.26f, 1.0f);
	const FLinearColor DialogueTextColor(0.93f, 0.94f, 0.96f, 1.0f);
	const FLinearColor DialogueButtonColor(0.1f, 0.13f, 0.18f, 1.0f);
}

void SUODialoguePanel::Construct(const FArguments& InArgs)
{
	OwnerController = InArgs._OwnerController;

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 60.0f))
		[
			SNew(SBox)
			.WidthOverride(880.0f)
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(DialoguePanelColor)
				.Padding(FMargin(28.0f, 20.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SAssignNew(SpeakerText, STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
						.ColorAndOpacity(DialogueAccentColor)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 8.0f, 0.0f, 14.0f))
					[
						SAssignNew(BodyText, STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 15))
						.ColorAndOpacity(DialogueTextColor)
						.WrapTextAt(820.0f)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SAssignNew(ResponseBox, SVerticalBox)
					]
				]
			]
		]
	];
}

void SUODialoguePanel::SetView(const FText& Speaker, const FText& Body, const TArray<FText>& Responses)
{
	if (SpeakerText.IsValid())
	{
		SpeakerText->SetText(Speaker.ToUpper());
	}
	if (BodyText.IsValid())
	{
		BodyText->SetText(Body);
	}
	if (!ResponseBox.IsValid())
	{
		return;
	}

	ResponseBox->ClearChildren();
	ResponseCount = Responses.Num();

	for (int32 Index = 0; Index < Responses.Num(); ++Index)
	{
		// Keyboard number and controller face button for this response.
		static const TCHAR* PadNames[] = { TEXT("A"), TEXT("B"), TEXT("X"), TEXT("Y"), TEXT("LB"), TEXT("RB") };
		const FString KeyHint = Index < 6
			? FString::Printf(TEXT("%d / %s"), Index + 1, PadNames[Index])
			: FString::Printf(TEXT("%d"), Index + 1);
		const FText Label = FText::Format(FText::FromString(TEXT("[{0}]   {1}")), FText::FromString(KeyHint), Responses[Index]);

		ResponseBox->AddSlot()
		.AutoHeight()
		.Padding(FMargin(0.0f, 3.0f))
		[
			SNew(SButton)
			.HAlign(HAlign_Left)
			.ContentPadding(FMargin(16.0f, 8.0f))
			.ButtonColorAndOpacity(DialogueButtonColor)
			.OnClicked(FOnClicked::CreateSP(this, &SUODialoguePanel::OnResponseClicked, Index))
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
				.ColorAndOpacity(DialogueTextColor)
				.WrapTextAt(780.0f)
			]
		];
	}
}

FReply SUODialoguePanel::OnResponseClicked(int32 Index)
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->SelectDialogueResponse(Index);
	}
	return FReply::Handled();
}

FReply SUODialoguePanel::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	const FKey NumberKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	const int32 NumberKeyCount = static_cast<int32>(UE_ARRAY_COUNT(NumberKeys));
	for (int32 Index = 0; Index < NumberKeyCount && Index < ResponseCount; ++Index)
	{
		if (Key == NumberKeys[Index])
		{
			return OnResponseClicked(Index);
		}
	}

	const FKey PadKeys[] = { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder };
	const int32 PadKeyCount = static_cast<int32>(UE_ARRAY_COUNT(PadKeys));
	for (int32 Index = 0; Index < PadKeyCount && Index < ResponseCount; ++Index)
	{
		if (Key == PadKeys[Index])
		{
			return OnResponseClicked(Index);
		}
	}

	if (ResponseCount == 1 && !InKeyEvent.IsRepeat() && (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::E))
	{
		return OnResponseClicked(0);
	}

	return FReply::Unhandled();
}
