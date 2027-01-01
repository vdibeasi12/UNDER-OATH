#include "UI/SUOMainMenu.h"
#include "Core/UOGameInstance.h"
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

	UUOGameInstance* MenuGameInstance(const TWeakObjectPtr<AUOPlayerController>& Controller)
	{
		return Controller.IsValid() ? Controller->GetGameInstance<UUOGameInstance>() : nullptr;
	}

	bool IsMenuBackKey(const FKey& Key)
	{
		return Key == EKeys::Escape || Key == EKeys::BackSpace || Key == EKeys::Gamepad_FaceButton_Right;
	}
}

void SUOMainMenu::Construct(const FArguments& InArgs)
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
			.BorderBackgroundColor(MenuBackdropColor)
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.Padding(FMargin(120.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(SBox)
			.WidthOverride(500.0f)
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
				.Padding(FMargin(4.0f, 0.0f, 0.0f, 30.0f))
				[
					SNew(STextBlock)
					.Text(MenuLabel(TEXT("UNDER OATH")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
					.ColorAndOpacity(MenuAccentColor)
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SAssignNew(PageBox, SVerticalBox)
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(4.0f, 18.0f, 0.0f, 0.0f))
				[
					SAssignNew(StatusText, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
					.ColorAndOpacity(MenuAccentColor)
					.WrapTextAt(480.0f)
				]
			]
		]

		// Right-hand side: the mission list on the main menu, the controls guide on the options page.
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.0f, 0.0f, 60.0f, 0.0f))
		[
			SNew(SBox)
			.WidthOverride(680.0f)
			[
				SAssignNew(SideBox, SVerticalBox)
			]
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 32.0f, 24.0f))
		[
			SNew(STextBlock)
			.Text(MenuLabel(TEXT("v0.35.0  Open world, combat  -  greybox placeholders")))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))
			.ColorAndOpacity(MenuMutedColor)
		]
	];

	RebuildPage();
}

TSharedRef<SWidget> SUOMainMenu::MakeButton(const FText& InLabel, const FOnClicked& OnClicked, bool bEnabled)
{
	return SNew(SBox)
		.Padding(FMargin(0.0f, 4.0f))
		[
			SNew(SButton)
			.IsEnabled(bEnabled)
			.IsFocusable(false)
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

TSharedRef<SWidget> SUOMainMenu::MakeNote(const FText& Text)
{
	return SNew(SBox)
		.Padding(FMargin(4.0f, 2.0f, 0.0f, 10.0f))
		[
			SNew(STextBlock)
			.Text(Text)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
			.ColorAndOpacity(MenuMutedColor)
			.WrapTextAt(480.0f)
		];
}

void SUOMainMenu::SetMode(bool bInPauseMode, bool bInHasSave)
{
	bPauseMode = bInPauseMode;
	bHasSave = bInHasSave;
	bShowCredits = false;
	Page = EUOMenuPage::Root;
	SetStatus(FText::GetEmpty());
	RebuildPage();
}

void SUOMainMenu::ShowPage(EUOMenuPage NewPage)
{
	Page = NewPage;
	bShowCredits = false;
	SetStatus(FText::GetEmpty());
	RebuildPage();
}

void SUOMainMenu::RebuildPage()
{
	if (!PageBox.IsValid() || !SideBox.IsValid())
	{
		return;
	}

	PageBox->ClearChildren();
	SideBox->ClearChildren();
	MissionCount = 0;

	switch (Page)
	{
	case EUOMenuPage::Load:
		BuildSlotPage(false);
		break;
	case EUOMenuPage::Save:
		BuildSlotPage(true);
		break;
	case EUOMenuPage::Settings:
		BuildSettingsPage();
		BuildControlsGuide();
		break;
	case EUOMenuPage::Character:
		BuildCharacterPage();
		break;
	default:
		BuildRootPage();
		if (!bPauseMode)
		{
			BuildMissionList();
		}
		break;
	}
}

void SUOMainMenu::BuildRootPage()
{
	if (bPauseMode)
	{
		PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("RESUME   [A]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnResume)) ];
		PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("SAVE GAME   [X]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnOpenPage, EUOMenuPage::Save)) ];
		PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("LOAD GAME")), FOnClicked::CreateSP(this, &SUOMainMenu::OnOpenPage, EUOMenuPage::Load), bHasSave) ];
		PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("SETTINGS AND CONTROLS   [View]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnOpenPage, EUOMenuPage::Settings)) ];
		PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("QUIT TO MAIN MENU   [Y]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnQuitToMainMenu)) ];
		PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("EXIT")), FOnClicked::CreateSP(this, &SUOMainMenu::OnExit)) ];
		return;
	}

	PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("NEW GAME   [A]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnNewGame)) ];
	PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("CONTINUE   [X]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnContinue), bHasSave) ];
	PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("LOAD GAME   [Y]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnOpenPage, EUOMenuPage::Load), bHasSave) ];
	PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("YOUR DETECTIVE")), FOnClicked::CreateSP(this, &SUOMainMenu::OnOpenPage, EUOMenuPage::Character)) ];
	PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("SETTINGS AND CONTROLS   [View]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnOpenPage, EUOMenuPage::Settings)) ];
	PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("CREDITS")), FOnClicked::CreateSP(this, &SUOMainMenu::OnCredits)) ];
	PageBox->AddSlot().AutoHeight()[ MakeButton(MenuLabel(TEXT("EXIT")), FOnClicked::CreateSP(this, &SUOMainMenu::OnExit)) ];

	if (bShowCredits)
	{
		PageBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
		[
			MakeNote(MenuLabel(TEXT("BLACKRIDGE: Under Oath\nWhat is the price of justice?\nConcept and direction: the project owner\nBuilt with Unreal Engine 5")))
		];
	}
}

FText SUOMainMenu::DescribeSlot(int32 SlotIndex) const
{
	const bool bAuto = SlotIndex == UUOGameInstance::AutoSlotIndex;
	const FString Name = bAuto ? FString(TEXT("AUTOSAVE")) : FString::Printf(TEXT("SLOT %d"), SlotIndex + 1);

	FUOSaveSlotInfo Info;
	if (const UUOGameInstance* GameInstance = MenuGameInstance(OwnerController))
	{
		Info = GameInstance->GetSlotInfo(SlotIndex);
	}
	if (!Info.bExists)
	{
		return FText::FromString(FString::Printf(TEXT("[%d]   %s   -   empty"), SlotIndex + 1, *Name));
	}

	const FDateTime LocalTime = Info.SavedAtUtc + (FDateTime::Now() - FDateTime::UtcNow());
	return FText::FromString(FString::Printf(TEXT("[%d]   %s   -   %s\n        %s"),
		SlotIndex + 1, *Name, *LocalTime.ToString(TEXT("%Y-%m-%d %H:%M")), *Info.Summary));
}

void SUOMainMenu::BuildSlotPage(bool bSaving)
{
	const UUOGameInstance* GameInstance = MenuGameInstance(OwnerController);

	PageBox->AddSlot().AutoHeight()
	[
		MakeNote(MenuLabel(bSaving
			? TEXT("SAVE GAME\nPick a slot. Saving over a used slot replaces it.  Keys 1-3, or controller A / X / Y.")
			: TEXT("LOAD GAME\nPick a save.  Keys 1-4, or controller A / X / Y for slots 1-3.")))
	];

	const int32 SlotCount = bSaving ? UUOGameInstance::ManualSlotCount : UUOGameInstance::TotalSlotCount;
	for (int32 SlotIndex = 0; SlotIndex < SlotCount; ++SlotIndex)
	{
		const bool bExists = GameInstance && GameInstance->GetSlotInfo(SlotIndex).bExists;
		const FOnClicked Click = bSaving
			? FOnClicked::CreateSP(this, &SUOMainMenu::OnSaveSlot, SlotIndex)
			: FOnClicked::CreateSP(this, &SUOMainMenu::OnLoadSlot, SlotIndex);
		PageBox->AddSlot().AutoHeight()[ MakeButton(DescribeSlot(SlotIndex), Click, bSaving || bExists) ];
	}

	PageBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 10.0f, 0.0f, 0.0f))
	[
		MakeButton(MenuLabel(TEXT("BACK   [B]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnOpenPage, EUOMenuPage::Root))
	];
}

FText SUOMainMenu::DescribeSetting(int32 Row) const
{
	FUOUserSettings Settings;
	if (const UUOGameInstance* GameInstance = MenuGameInstance(OwnerController))
	{
		Settings = GameInstance->GetUserSettings();
	}

	FString Line;
	switch (Row)
	{
	case 0: Line = FString::Printf(TEXT("Mouse sensitivity:   %.1f"), Settings.MouseSensitivity); break;
	case 1: Line = FString::Printf(TEXT("Controller stick sensitivity:   %.1f"), Settings.StickSensitivity); break;
	case 2: Line = FString::Printf(TEXT("Invert mouse up/down:   %s"), Settings.bInvertMouseY ? TEXT("ON") : TEXT("OFF")); break;
	default: Line = FString::Printf(TEXT("Invert stick up/down:   %s"), Settings.bInvertStickY ? TEXT("ON") : TEXT("OFF")); break;
	}

	return FText::FromString((Row == SelectedSettingsRow ? TEXT(">  ") : TEXT("    ")) + Line);
}

void SUOMainMenu::BuildSettingsPage()
{
	PageBox->AddSlot().AutoHeight()
	[
		MakeNote(MenuLabel(TEXT("SETTINGS\nClick - or +, or use up/down to pick a line and left/right to change it (arrow keys, D-pad or left stick). Changes are saved straight away.")))
	];

	for (int32 Row = 0; Row < SettingsRowCount; ++Row)
	{
		PageBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(DescribeSetting(Row))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
				.ColorAndOpacity(Row == SelectedSettingsRow ? MenuAccentColor : MenuTextColor)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(6.0f, 0.0f))
			[
				SNew(SButton)
				.IsFocusable(false)
				.ContentPadding(FMargin(14.0f, 6.0f))
				.ButtonColorAndOpacity(MenuButtonColor)
				.OnClicked(FOnClicked::CreateSP(this, &SUOMainMenu::OnAdjustSetting, Row, -1))
				[
					SNew(STextBlock)
					.Text(MenuLabel(TEXT("-")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
					.ColorAndOpacity(MenuTextColor)
				]
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SButton)
				.IsFocusable(false)
				.ContentPadding(FMargin(14.0f, 6.0f))
				.ButtonColorAndOpacity(MenuButtonColor)
				.OnClicked(FOnClicked::CreateSP(this, &SUOMainMenu::OnAdjustSetting, Row, 1))
				[
					SNew(STextBlock)
					.Text(MenuLabel(TEXT("+")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
					.ColorAndOpacity(MenuTextColor)
				]
			]
		];
	}

	PageBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
	[
		MakeButton(MenuLabel(TEXT("BACK   [B]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnOpenPage, EUOMenuPage::Root))
	];
}

FText SUOMainMenu::DescribeCharacter(int32 Row) const
{
	FUOCharacterProfile Profile;
	if (const UUOGameInstance* GameInstance = MenuGameInstance(OwnerController))
	{
		Profile = GameInstance->GetPendingProfile();
	}

	FString Line;
	switch (Row)
	{
	case 0: Line = FString::Printf(TEXT("Name:   Detective %s"), *FUOCharacterOptions::Name(Profile.NameIndex)); break;
	case 1: Line = FString::Printf(TEXT("Jacket:   %s"), *FUOCharacterOptions::JacketName(Profile.Jacket)); break;
	case 2: Line = FString::Printf(TEXT("Build:   %s"), *FUOCharacterOptions::BuildName(Profile.Build)); break;
	default: Line = FString::Printf(TEXT("Background:   %s"), FUOCharacterOptions::Background(Profile.Background).Name); break;
	}
	return FText::FromString((Row == SelectedSettingsRow ? TEXT(">  ") : TEXT("    ")) + Line);
}

void SUOMainMenu::BuildCharacterPage()
{
	PageBox->AddSlot().AutoHeight()
	[
		MakeNote(MenuLabel(TEXT("YOUR DETECTIVE\nUsed for the next new game. Up/down picks a line, left/right changes it (arrow keys, D-pad or left stick), or click - and +.")))
	];

	for (int32 Row = 0; Row < SettingsRowCount; ++Row)
	{
		PageBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(DescribeCharacter(Row))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
				.ColorAndOpacity(Row == SelectedSettingsRow ? MenuAccentColor : MenuTextColor)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(6.0f, 0.0f))
			[
				SNew(SButton)
				.IsFocusable(false)
				.ContentPadding(FMargin(14.0f, 6.0f))
				.ButtonColorAndOpacity(MenuButtonColor)
				.OnClicked(FOnClicked::CreateSP(this, &SUOMainMenu::OnAdjustCharacter, Row, -1))
				[
					SNew(STextBlock)
					.Text(MenuLabel(TEXT("-")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
					.ColorAndOpacity(MenuTextColor)
				]
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SButton)
				.IsFocusable(false)
				.ContentPadding(FMargin(14.0f, 6.0f))
				.ButtonColorAndOpacity(MenuButtonColor)
				.OnClicked(FOnClicked::CreateSP(this, &SUOMainMenu::OnAdjustCharacter, Row, 1))
				[
					SNew(STextBlock)
					.Text(MenuLabel(TEXT("+")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
					.ColorAndOpacity(MenuTextColor)
				]
			]
		];
	}

	// What the chosen background gives.
	FUOCharacterProfile Profile;
	if (const UUOGameInstance* GameInstance = MenuGameInstance(OwnerController))
	{
		Profile = GameInstance->GetPendingProfile();
	}
	const FUOCharacterOptions::FBackground& Background = FUOCharacterOptions::Background(Profile.Background);
	PageBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 10.0f, 0.0f, 0.0f))
	[
		MakeNote(FText::FromString(FString::Printf(TEXT("%s  A small head start: +%d to one part of your service record."), Background.Description, Background.Bonus)))
	];

	PageBox->AddSlot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
	[
		MakeButton(MenuLabel(TEXT("BACK   [B]")), FOnClicked::CreateSP(this, &SUOMainMenu::OnOpenPage, EUOMenuPage::Root))
	];
}

void SUOMainMenu::AdjustCharacter(int32 Row, int32 Direction)
{
	UUOGameInstance* GameInstance = MenuGameInstance(OwnerController);
	if (!GameInstance || Direction == 0)
	{
		return;
	}

	FUOCharacterProfile& Profile = GameInstance->GetMutablePendingProfile();
	switch (Row)
	{
	case 0: Profile.NameIndex = FUOCharacterOptions::Wrap(Profile.NameIndex + Direction, FUOCharacterOptions::NameCount()); break;
	case 1: Profile.Jacket = FUOCharacterOptions::Wrap(Profile.Jacket + Direction, FUOCharacterOptions::JacketCount()); break;
	case 2: Profile.Build = FUOCharacterOptions::Wrap(Profile.Build + Direction, FUOCharacterOptions::BuildCount()); break;
	default: Profile.Background = FUOCharacterOptions::Wrap(Profile.Background + Direction, FUOCharacterOptions::BackgroundCount()); break;
	}

	GameInstance->SaveUserSettings();
	SelectedSettingsRow = FMath::Clamp(Row, 0, SettingsRowCount - 1);
	RebuildPage();
}

FReply SUOMainMenu::OnAdjustCharacter(int32 Row, int32 Direction)
{
	AdjustCharacter(Row, Direction);
	return FReply::Handled();
}

void SUOMainMenu::AdjustSetting(int32 Row, int32 Direction)
{
	UUOGameInstance* GameInstance = MenuGameInstance(OwnerController);
	if (!GameInstance || Direction == 0)
	{
		return;
	}

	FUOUserSettings& Settings = GameInstance->GetMutableUserSettings();
	const float Step = 0.1f * static_cast<float>(Direction);
	switch (Row)
	{
	case 0: Settings.MouseSensitivity = FMath::RoundToFloat((Settings.MouseSensitivity + Step) * 10.0f) / 10.0f; break;
	case 1: Settings.StickSensitivity = FMath::RoundToFloat((Settings.StickSensitivity + Step) * 10.0f) / 10.0f; break;
	case 2: Settings.bInvertMouseY = !Settings.bInvertMouseY; break;
	default: Settings.bInvertStickY = !Settings.bInvertStickY; break;
	}

	GameInstance->SaveUserSettings();
	SelectedSettingsRow = FMath::Clamp(Row, 0, SettingsRowCount - 1);
	RebuildPage();
}

void SUOMainMenu::BuildControlsGuide()
{
	SideBox->AddSlot().AutoHeight().Padding(FMargin(4.0f, 0.0f, 0.0f, 8.0f))
	[
		SNew(STextBlock)
		.Text(MenuLabel(TEXT("CONTROLS")))
		.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
		.ColorAndOpacity(MenuAccentColor)
	];

	const TCHAR* Lines[] =
	{
		TEXT("ACTION                KEYBOARD            CONTROLLER"),
		TEXT("Move                  W A S D             Left stick"),
		TEXT("Look                  Mouse               Right stick"),
		TEXT("Sprint                Shift               Click left stick, RB or RT"),
		TEXT("Crouch                C or Ctrl           B"),
		TEXT("Jump                  Space               A"),
		TEXT("Interact / talk       E                   X"),
		TEXT("Pause menu            Tab or Esc          Menu button"),
		TEXT(""),
		TEXT("WEAPON"),
		TEXT("Draw / holster        Q                   Y"),
		TEXT("Aim (hold)            Right mouse         LT"),
		TEXT("Fire (while aiming)   Left mouse          RT"),
		TEXT("Reload                R                   D-pad left"),
		TEXT("Next weapon           F                   D-pad right  (pistol, shotgun, taser)"),
		TEXT("Phone and gear        P                   D-pad up"),
		TEXT(""),
		TEXT("IN A CAR"),
		TEXT("Get in / out          E                   X  (Y also gets out)"),
		TEXT("Accelerate / reverse  W / S               RT / LT, or left stick"),
		TEXT("Steer                 A / D               Left stick"),
		TEXT("Handbrake             Space               A"),
		TEXT("Lights and siren      H                   RB  (police car only)"),
		TEXT("Police computer       C                   LB  (police car only)"),
		TEXT(""),
		TEXT("IN A CONVERSATION"),
		TEXT("Pick a reply          1 to 6              A B X Y, then LB RB"),
		TEXT(""),
		TEXT("IN MENUS"),
		TEXT("Back                  Esc                 B"),
	};

	for (const TCHAR* Line : Lines)
	{
		SideBox->AddSlot().AutoHeight().Padding(FMargin(4.0f, 2.0f))
		[
			SNew(STextBlock)
			.Text(MenuLabel(Line))
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 9))
			.ColorAndOpacity(MenuTextColor)
		];
	}
}

void SUOMainMenu::BuildMissionList()
{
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

	SideBox->AddSlot().AutoHeight().Padding(FMargin(4.0f, 0.0f, 0.0f, 2.0f))
	[
		SNew(STextBlock)
		.Text(MenuLabel(TEXT("START AT A MISSION")))
		.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
		.ColorAndOpacity(MenuAccentColor)
	];
	SideBox->AddSlot().AutoHeight().Padding(FMargin(4.0f, 0.0f, 0.0f, 10.0f))
	[
		SNew(STextBlock)
		.Text(MenuLabel(TEXT("Earlier missions are filled in for you. Click one, or press 1-9 for the first nine.")))
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))
		.ColorAndOpacity(MenuMutedColor)
		.WrapTextAt(400.0f)
	];

	// Two columns, so twenty-five missions fit on one screen.
	TSharedPtr<SVerticalBox> Columns[2];
	SideBox->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
		[
			SAssignNew(Columns[0], SVerticalBox)
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SAssignNew(Columns[1], SVerticalBox)
		]
	];

	const int32 PerColumn = (Titles.Num() + 1) / 2;
	for (int32 Index = 0; Index < Titles.Num(); ++Index)
	{
		const FText ButtonLabel = FText::Format(FText::FromString(TEXT("{0}.  {1}")), FText::AsNumber(Index + 1), Titles[Index]);
		Columns[Index < PerColumn ? 0 : 1]->AddSlot().AutoHeight().Padding(FMargin(0.0f, 1.0f))
		[
			SNew(SButton)
			.IsFocusable(false)
			.HAlign(HAlign_Left)
			.ContentPadding(FMargin(12.0f, 3.0f))
			.ButtonColorAndOpacity(MenuButtonColor)
			.OnClicked(FOnClicked::CreateSP(this, &SUOMainMenu::OnJumpToMission, Index))
			[
				SNew(STextBlock)
				.Text(ButtonLabel)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				.ColorAndOpacity(MenuTextColor)
			]
		];
	}
}

FReply SUOMainMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (InKeyEvent.IsRepeat())
	{
		return FReply::Unhandled();
	}

	const FKey NumberKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	const int32 NumberKeyCount = static_cast<int32>(UE_ARRAY_COUNT(NumberKeys));
	int32 NumberPressed = INDEX_NONE;
	for (int32 Index = 0; Index < NumberKeyCount; ++Index)
	{
		if (Key == NumberKeys[Index])
		{
			NumberPressed = Index;
			break;
		}
	}

	if (Page == EUOMenuPage::Load || Page == EUOMenuPage::Save)
	{
		const bool bSaving = Page == EUOMenuPage::Save;
		int32 SlotIndex = NumberPressed;
		if (Key == EKeys::Gamepad_FaceButton_Bottom) { SlotIndex = 0; }
		else if (Key == EKeys::Gamepad_FaceButton_Left) { SlotIndex = 1; }
		else if (Key == EKeys::Gamepad_FaceButton_Top) { SlotIndex = 2; }

		const int32 SlotCount = bSaving ? UUOGameInstance::ManualSlotCount : UUOGameInstance::TotalSlotCount;
		if (SlotIndex != INDEX_NONE && SlotIndex < SlotCount)
		{
			return bSaving ? OnSaveSlot(SlotIndex) : OnLoadSlot(SlotIndex);
		}
		if (IsMenuBackKey(Key) || Key == EKeys::Tab)
		{
			return OnOpenPage(EUOMenuPage::Root);
		}
		return FReply::Handled();
	}

	if (Page == EUOMenuPage::Settings || Page == EUOMenuPage::Character)
	{
		const bool bCharacterPage = Page == EUOMenuPage::Character;
		if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
		{
			SelectedSettingsRow = (SelectedSettingsRow + SettingsRowCount - 1) % SettingsRowCount;
			RebuildPage();
		}
		else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
		{
			SelectedSettingsRow = (SelectedSettingsRow + 1) % SettingsRowCount;
			RebuildPage();
		}
		else if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left)
		{
			if (bCharacterPage) { AdjustCharacter(SelectedSettingsRow, -1); } else { AdjustSetting(SelectedSettingsRow, -1); }
		}
		else if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right
			|| Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom)
		{
			if (bCharacterPage) { AdjustCharacter(SelectedSettingsRow, 1); } else { AdjustSetting(SelectedSettingsRow, 1); }
		}
		else if (IsMenuBackKey(Key) || Key == EKeys::Tab || Key == EKeys::Gamepad_Special_Left)
		{
			return OnOpenPage(EUOMenuPage::Root);
		}
		return FReply::Handled();
	}

	// Root page.
	if (Key == EKeys::Gamepad_Special_Left)
	{
		return OnOpenPage(EUOMenuPage::Settings);
	}

	if (bPauseMode)
	{
		if (IsMenuBackKey(Key) || Key == EKeys::Tab || Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Gamepad_Special_Right)
		{
			return OnResume();
		}
		if (Key == EKeys::Gamepad_FaceButton_Left)
		{
			return OnOpenPage(EUOMenuPage::Save);
		}
		if (Key == EKeys::Gamepad_FaceButton_Top)
		{
			return OnQuitToMainMenu();
		}
		return FReply::Unhandled();
	}

	if (NumberPressed != INDEX_NONE && NumberPressed < MissionCount)
	{
		return OnJumpToMission(NumberPressed);
	}
	if (Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		return OnNewGame();
	}
	if (Key == EKeys::Gamepad_FaceButton_Left && bHasSave)
	{
		return OnContinue();
	}
	if (Key == EKeys::Gamepad_FaceButton_Top && bHasSave)
	{
		return OnOpenPage(EUOMenuPage::Load);
	}
	return FReply::Unhandled();
}

FReply SUOMainMenu::OnOpenPage(EUOMenuPage NewPage)
{
	ShowPage(NewPage);
	return FReply::Handled();
}

FReply SUOMainMenu::OnLoadSlot(int32 SlotIndex)
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		if (!Controller->LoadGameFromSlot(SlotIndex))
		{
			SetStatus(MenuLabel(TEXT("That slot is empty or could not be loaded.")));
		}
	}
	return FReply::Handled();
}

FReply SUOMainMenu::OnSaveSlot(int32 SlotIndex)
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		const bool bSaved = Controller->SaveCurrentGame(SlotIndex);
		bHasSave = bHasSave || bSaved;
		RebuildPage();
		SetStatus(bSaved
			? FText::FromString(FString::Printf(TEXT("Saved to slot %d."), SlotIndex + 1))
			: MenuLabel(TEXT("Save failed. See the output log.")));
	}
	return FReply::Handled();
}

FReply SUOMainMenu::OnAdjustSetting(int32 Row, int32 Direction)
{
	AdjustSetting(Row, Direction);
	return FReply::Handled();
}

FReply SUOMainMenu::OnJumpToMission(int32 MissionIndex)
{
	if (AUOPlayerController* Controller = OwnerController.Get())
	{
		Controller->StartAtMission(MissionIndex);
	}
	return FReply::Handled();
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
	RebuildPage();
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
