#include "UI/SUOMainMenu.h"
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
	const FLinearColor MenuBackdropColor(0.01f, 0.015f, 0.03f, 0.82f);
	const FLinearColor MenuAccentColor(0.83f, 0.66f, 0.26f, 1.0f);
	const FLinearColor MenuTextColor(0.93f, 0.94f, 0.96f, 1.0f);
	const FLinearColor MenuMutedColor(0.6f, 0.63f, 0.68f, 1.0f);
	const FLinearColor MenuButtonColor(0.1f, 0.13f, 0.18f, 1.0f);

	FText MenuLabel(const TCHAR* Text)
	{
		return FText::FromString(Text);
	}
}

void SUOMainMenu::Construct(const FArguments& InArgs)
{
	OwnerController = InArgs._OwnerController;

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");

	const TAttribute<EVisibility> Always(EVisibility::Visible);
	const TAttribute<EVisibility> MainOnly = TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateSP(this, &SUOMainMenu::GetMainOnlyVisibility));
	const TAttribute<EVisibility> PauseOnly = TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateSP(this, &SUOMainMenu::GetPauseOnlyVisibility));
	const TAttribute<bool> Enabled(true);
	const TAttribute<bool> Disabled(false);
	const TAttribute<bool> ContinueEnabled = TAttribute<bool>::Create(TAttribute<bool>::FGetter::CreateSP(this, &SUOMainMenu::CanContinue));

	ChildSlot
	[
		SNew(SOverlay)

		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(MenuBackdropColor)
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.Padding(FMargin(120.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(SBox)
			.WidthOverride(480.0f)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(MenuLabel(TEXT("BLACKRIDGE")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 54))
					.ColorAndOpacity(MenuTextColor)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(4.0f, 0.0f, 0.0f, 36.0f))
				[
					SNew(STextBlock)
					.Text(MenuLabel(TEXT("UNDER OATH")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
					.ColorAndOpacity(MenuAccentColor)
				]

				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("RESUME   [A]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnResume), PauseOnly, Enabled)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("SAVE GAME   [X]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnSave), PauseOnly, Enabled)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("NEW GAME   [A]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnNewGame), MainOnly, Enabled)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("CONTINUE   [X]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnContinue), MainOnly, ContinueEnabled)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("LOAD GAME  (Phase 4)")), FOnClicked(), MainOnly, Disabled)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("CHARACTER CUSTOMIZATION  (Phase 2)")), FOnClicked(), MainOnly, Disabled)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("SETTINGS  (Phase 2)")), FOnClicked(), Always, Disabled)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("CREDITS")), FOnClicked::CreateSP(this, &SUOMainMenu::OnCredits), MainOnly, Enabled)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("QUIT TO MAIN MENU   [Y]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnQuitToMainMenu), PauseOnly, Enabled)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(MenuLabel(TEXT("EXIT")), FOnClicked::CreateSP(this, &SUOMainMenu::OnExit), Always, Enabled)
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(4.0f, 18.0f, 0.0f, 0.0f))
				[
					SAssignNew(StatusText, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
					.ColorAndOpacity(MenuAccentColor)
					.WrapTextAt(460.0f)
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(4.0f, 12.0f, 0.0f, 0.0f))
				[
					SNew(STextBlock)
					.Visibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateSP(this, &SUOMainMenu::GetCreditsVisibility)))
					.Text(MenuLabel(TEXT("BLACKRIDGE: Under Oath\nWhat is the price of justice?\nConcept and direction: the project owner\nBuilt with Unreal Engine 5")))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
					.ColorAndOpacity(MenuMutedColor)
					.WrapTextAt(460.0f)
				]
			]
		]

		// Mission list, right-hand side of the main menu.
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.0f, 0.0f, 120.0f, 0.0f))
		[
			SNew(SBox)
			.WidthOverride(420.0f)
			.Visibility(MainOnly)
			[
				SAssignNew(MissionBox, SVerticalBox)
			]
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 32.0f, 24.0f))
		[
			SNew(STextBlock)
			.Text(MenuLabel(TEXT("v0.1.0  Phase 1 foundation  -  greybox placeholders")))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))
			.ColorAndOpacity(MenuMutedColor)
		]
	];
}

TSharedRef<SWidget> SUOMainMenu::MakeButton(const FText& InLabel, const FOnClicked& OnClicked, const TAttribute<EVisibility>& InVisibility, const TAttribute<bool>& InEnabled)
{
	return SNew(SBox)
		.Visibility(InVisibility)
		.Padding(FMargin(0.0f, 4.0f))
		[
			SNew(SButton)
			.IsEnabled(InEnabled)
			.OnClicked(OnClicked)
			.HAlign(HAlign_Left)
			.ContentPadding(FMargin(20.0f, 10.0f))
			.ButtonColorAndOpacity(MenuButtonColor)
			[
				SNew(STextBlock)
				.Text(InLabel)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
				.ColorAndOpacity(MenuTextColor)
			]
		];
}

void SUOMainMenu::SetMode(bool bInPauseMode, bool bInHasSave)
{
	bPauseMode = bInPauseMode;
	bHasSave = bInHasSave;
	bShowCredits = false;
	SetStatus(FText::GetEmpty());
	RebuildMissionList();
}

void SUOMainMenu::RebuildMissionList()
{
	if (!MissionBox.IsValid())
	{
		return;
	}

	MissionBox->ClearChildren();
	MissionCount = 0;

	TArray<FText> Titles;
	if (const AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->GetMissionTitles(Titles);
	}
	if (Titles.Num() == 0)
	{
		return;
	}
	MissionCount = Titles.Num();

	MissionBox->AddSlot().AutoHeight().Padding(FMargin(4.0f, 0.0f, 0.0f, 2.0f))
	[
		SNew(STextBlock)
		.Text(MenuLabel(TEXT("START AT A MISSION")))
		.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
		.ColorAndOpacity(MenuAccentColor)
	];
	MissionBox->AddSlot().AutoHeight().Padding(FMargin(4.0f, 0.0f, 0.0f, 10.0f))
	[
		SNew(STextBlock)
		.Text(MenuLabel(TEXT("Earlier missions are filled in for you. Press the number key or click.")))
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))
		.ColorAndOpacity(MenuMutedColor)
		.WrapTextAt(400.0f)
	];

	for (int32 Index = 0; Index < Titles.Num(); ++Index)
	{
		const FText ButtonLabel = FText::Format(FText::FromString(TEXT("[{0}]   {1}")), FText::AsNumber(Index + 1), Titles[Index]);
		MissionBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
		[
			SNew(SButton)
			.HAlign(HAlign_Left)
			.ContentPadding(FMargin(16.0f, 8.0f))
			.ButtonColorAndOpacity(MenuButtonColor)
			.OnClicked(FOnClicked::CreateSP(this, &SUOMainMenu::OnJumpToMission, Index))
			[
				SNew(STextBlock)
				.Text(ButtonLabel)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
				.ColorAndOpacity(MenuTextColor)
			]
		];
	}
}

FReply SUOMainMenu::OnJumpToMission(int32 MissionIndex)
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->StartAtMission(MissionIndex);
	}
	return FReply::Handled();
}

FReply SUOMainMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (InKeyEvent.IsRepeat())
	{
		return FReply::Unhandled();
	}

	if (bPauseMode)
	{
		if (Key == EKeys::Escape || Key == EKeys::Tab || Key == EKeys::Gamepad_FaceButton_Bottom
			|| Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right)
		{
			return OnResume();
		}
		if (Key == EKeys::Gamepad_FaceButton_Left)
		{
			return OnSave();
		}
		if (Key == EKeys::Gamepad_FaceButton_Top)
		{
			return OnQuitToMainMenu();
		}
		return FReply::Unhandled();
	}

	const FKey NumberKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	const int32 NumberKeyCount = static_cast<int32>(UE_ARRAY_COUNT(NumberKeys));
	for (int32 Index = 0; Index < NumberKeyCount && Index < MissionCount; ++Index)
	{
		if (Key == NumberKeys[Index])
		{
			return OnJumpToMission(Index);
		}
	}

	if (Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		return OnNewGame();
	}
	if (Key == EKeys::Gamepad_FaceButton_Left && bHasSave)
	{
		return OnContinue();
	}
	return FReply::Unhandled();
}

EVisibility SUOMainMenu::GetMainOnlyVisibility() const
{
	return bPauseMode ? EVisibility::Collapsed : EVisibility::Visible;
}

EVisibility SUOMainMenu::GetPauseOnlyVisibility() const
{
	return bPauseMode ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SUOMainMenu::GetCreditsVisibility() const
{
	return (bShowCredits && !bPauseMode) ? EVisibility::Visible : EVisibility::Collapsed;
}

bool SUOMainMenu::CanContinue() const
{
	return bHasSave;
}

FReply SUOMainMenu::OnNewGame()
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->StartNewGame();
	}
	return FReply::Handled();
}

FReply SUOMainMenu::OnContinue()
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		if (!Controller->ContinueGame())
		{
			SetStatus(MenuLabel(TEXT("The save could not be loaded.")));
		}
	}
	return FReply::Handled();
}

FReply SUOMainMenu::OnResume()
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->CloseMenu();
	}
	return FReply::Handled();
}

FReply SUOMainMenu::OnSave()
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		const bool bSaved = Controller->SaveCurrentGame();
		bHasSave = bHasSave || bSaved;
		SetStatus(MenuLabel(bSaved ? TEXT("Game saved.") : TEXT("Save failed. See the output log.")));
	}
	return FReply::Handled();
}

FReply SUOMainMenu::OnQuitToMainMenu()
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->OpenMainMenu();
	}
	return FReply::Handled();
}

FReply SUOMainMenu::OnCredits()
{
	bShowCredits = !bShowCredits;
	return FReply::Handled();
}

FReply SUOMainMenu::OnExit()
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->QuitToDesktop();
	}
	return FReply::Handled();
}

void SUOMainMenu::SetStatus(const FText& Text)
{
	if (StatusText.IsValid())
	{
		StatusText->SetText(Text);
	}
}
