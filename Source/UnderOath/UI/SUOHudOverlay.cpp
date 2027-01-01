#include "UI/SUOHudOverlay.h"
#include "Core/UOGameInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "Combat/UOCombatComponent.h"
#include "GameFramework/Pawn.h"
#include "Player/UOPlayerController.h"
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
	OwnerController = InArgs._OwnerController;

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

		// Compass, top centre. North is +X in the world, east is +Y.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.0f, 24.0f, 0.0f, 0.0f))
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(HudPanelColor)
			.Padding(FMargin(16.0f, 6.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				[
					SAssignNew(CompassRibbonText, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Mono", 13))
					.ColorAndOpacity(HudTextColor)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				[
					SAssignNew(CompassMarkerText, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Mono", 13))
					.ColorAndOpacity(HudAccentColor)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				[
					SAssignNew(CompassTargetText, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
					.ColorAndOpacity(HudAccentColor)
				]
			]
		]

		// Undercover meter, below the compass. Only while a cover identity is in use.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.0f, 104.0f, 0.0f, 0.0f))
		[
			SAssignNew(CoverText, STextBlock)
			.Visibility(EVisibility::Collapsed)
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
			.ColorAndOpacity(HudTextColor)
			.ShadowOffset(FVector2D(1.0, 1.0))
			.ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f))
		]

		// Cash, top right.
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.0f, 28.0f, 36.0f, 0.0f))
		[
			SAssignNew(CashText, STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
			.ColorAndOpacity(FLinearColor(0.55f, 0.85f, 0.5f))
			.ShadowOffset(FVector2D(1.0, 1.0))
			.ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f))
		]

		// Health and ammunition, bottom left. Shown while the weapon is out or the detective is hurt.
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(32.0f, 0.0f, 0.0f, 40.0f))
		[
			SAssignNew(CombatStatusText, STextBlock)
			.Visibility(EVisibility::Collapsed)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
			.ColorAndOpacity(HudTextColor)
			.ShadowOffset(FVector2D(1.0, 1.0))
			.ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f))
		]

		// Aiming mark, centre. Only while aiming.
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SAssignNew(AimMarkText, STextBlock)
			.Visibility(EVisibility::Collapsed)
			.Text(FText::FromString(TEXT("[   ]")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
			.ColorAndOpacity(HudAccentColor)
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

void SUOHudOverlay::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	const AUOPlayerController* Controller = Cast<AUOPlayerController>(OwnerController.Get());
	if (!Controller || !Controller->PlayerCameraManager || !CompassRibbonText.IsValid() || !CompassMarkerText.IsValid() || !CompassTargetText.IsValid())
	{
		return;
	}

	// ---- Cash
	if (CashText.IsValid())
	{
		if (const UUOGameInstance* CashInstance = Controller->GetGameInstance<UUOGameInstance>())
		{
			const int32 CashNow = CashInstance->GetState().Cash;
			if (CashNow != CashShown)
			{
				CashShown = CashNow;
				CashText->SetText(FText::FromString(FString::Printf(TEXT("$%d"), CashNow)));
			}
		}
	}

	// ---- Undercover meter
	if (CoverText.IsValid())
	{
		FText ZoneName;
		float Suspicion = 0.0f;
		if (Controller->GetCover(ZoneName, Suspicion))
		{
			const int32 Filled = FMath::Clamp(FMath::RoundToInt32(Suspicion / 5.0f), 0, 20);
			const FString Bar = FString::ChrN(Filled, TEXT('#')) + FString::ChrN(20 - Filled, TEXT('.'));
			FString CoverLine = FString::Printf(TEXT("UNDERCOVER  %s  SUSPICION [%s]"), *ZoneName.ToString().ToUpper(), *Bar);
			if (const UUOGameInstance* GearInstance = Controller->GetGameInstance<UUOGameInstance>())
			{
				if (GearInstance->GetState().IsGearOn(FName(TEXT("radio"))))
				{
					CoverLine += TEXT("  RADIO ON");
				}
				if (GearInstance->GetState().IsGearOn(FName(TEXT("wire"))))
				{
					CoverLine += TEXT("  WIRE ON");
				}
			}
			CoverText->SetText(FText::FromString(CoverLine));
			CoverText->SetColorAndOpacity(Suspicion >= 60.0f ? FLinearColor(1.0f, 0.3f, 0.25f) : (Suspicion >= 25.0f ? HudAccentColor : HudTextColor));
			CoverText->SetVisibility(EVisibility::HitTestInvisible);
		}
		else
		{
			CoverText->SetVisibility(EVisibility::Collapsed);
		}
	}

	// ---- Health and ammunition
	if (CombatStatusText.IsValid() && AimMarkText.IsValid())
	{
		const UUOCombatComponent* Combat = Controller->GetPlayerCombat();
		const bool bDrawn = Combat && Combat->IsWeaponDrawn();
		const bool bHurt = Combat && Combat->GetHealth() < Combat->MaxHealth - 0.5f;

		// Losing health is said in words, in red, so being shot is never a mystery.
		if (Combat)
		{
			if (HealthLastFrame >= 0.0f && Combat->GetHealth() < HealthLastFrame - 0.5f)
			{
				UnderFireFor = 2.5f;
			}
			HealthLastFrame = Combat->GetHealth();
		}
		UnderFireFor = FMath::Max(UnderFireFor - InDeltaTime, 0.0f);

		if (Combat && (bDrawn || bHurt))
		{
			const int32 HealthShown = FMath::CeilToInt32(Combat->GetHealth());
			FString Line;
			if (!bDrawn)
			{
				Line = FString::Printf(TEXT("HEALTH %d"), HealthShown);
			}
			else if (Combat->IsReloading())
			{
				Line = FString::Printf(TEXT("HEALTH %d      %s  reloading...  / %d"), HealthShown, Combat->GetWeaponName(), Combat->GetAmmoInReserve());
			}
			else
			{
				Line = FString::Printf(TEXT("HEALTH %d      %s  %d / %d"), HealthShown, Combat->GetWeaponName(), Combat->GetAmmoInMagazine(), Combat->GetAmmoInReserve());
			}
			if (bDrawn && !Combat->IsAiming())
			{
				Line += Controller->IsUsingGamepad() ? TEXT("      hold LT to aim, RT to fire, D-pad right for next weapon") : TEXT("      hold right mouse to aim, left mouse to fire, F for next weapon");
			}
			if (UnderFireFor > 0.0f)
			{
				Line = FString(TEXT("YOU ARE BEING SHOT   ")) + Line;
			}
			CombatStatusText->SetText(FText::FromString(Line));
			CombatStatusText->SetColorAndOpacity(HealthShown <= 35 || UnderFireFor > 0.0f ? FLinearColor(1.0f, 0.3f, 0.25f) : HudTextColor);
			CombatStatusText->SetVisibility(EVisibility::HitTestInvisible);
		}
		else
		{
			CombatStatusText->SetVisibility(EVisibility::Collapsed);
		}
		AimMarkText->SetVisibility(Combat && Combat->IsAiming() ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	}

	// One character per 5 degrees. The ribbon shows 60 degrees either side of where the camera faces.
	static const int32 CellDegrees = 5;
	static const int32 CellCount = 360 / CellDegrees;
	static const int32 HalfWindow = 12;

	static FString Ribbon;
	if (Ribbon.IsEmpty())
	{
		for (int32 Cell = 0; Cell < CellCount; ++Cell)
		{
			Ribbon.AppendChar(Cell % 3 == 0 ? TEXT('|') : TEXT('.'));
		}
		const TCHAR* Names[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const int32 Start = Index * (CellCount / 8);
			for (int32 Letter = 0; Names[Index][Letter] != TEXT('\0'); ++Letter)
			{
				Ribbon[(Start + Letter) % CellCount] = Names[Index][Letter];
			}
		}
	}

	float Heading = FMath::Fmod(static_cast<float>(Controller->PlayerCameraManager->GetCameraRotation().Yaw), 360.0f);
	if (Heading < 0.0f)
	{
		Heading += 360.0f;
	}
	const int32 CentreCell = FMath::RoundToInt32(Heading / static_cast<float>(CellDegrees));

	FString RibbonLine;
	for (int32 Offset = -HalfWindow; Offset <= HalfWindow; ++Offset)
	{
		const int32 Cell = ((CentreCell + Offset) % CellCount + CellCount) % CellCount;
		RibbonLine.AppendChar(Ribbon[Cell]);
	}

	FString MarkerLine = FString::ChrN(HalfWindow * 2 + 1, TEXT(' '));
	FString TargetLine;

	FVector WaypointLocation;
	FText WaypointLabel;
	const APawn* ControlledPawn = Controller->GetPawn();
	if (ControlledPawn && Controller->GetWaypoint(WaypointLocation, WaypointLabel))
	{
		const FVector ToTarget = WaypointLocation - ControlledPawn->GetActorLocation();
		const float Bearing = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(ToTarget.Y, ToTarget.X)));
		const float Relative = FMath::FindDeltaAngleDegrees(Heading, Bearing);
		const int32 Metres = FMath::RoundToInt32(static_cast<float>(ToTarget.Size2D()) / 100.0f);

		const int32 MarkerOffset = FMath::RoundToInt32(Relative / static_cast<float>(CellDegrees));
		if (MarkerOffset < -HalfWindow)
		{
			MarkerLine[0] = TEXT('<');
		}
		else if (MarkerOffset > HalfWindow)
		{
			MarkerLine[HalfWindow * 2] = TEXT('>');
		}
		else
		{
			MarkerLine[HalfWindow + MarkerOffset] = TEXT('^');
		}

		const TCHAR* Turn = TEXT("ahead");
		if (FMath::Abs(Relative) > 135.0f)
		{
			Turn = TEXT("behind you");
		}
		else if (Relative < -20.0f)
		{
			Turn = TEXT("to your left");
		}
		else if (Relative > 20.0f)
		{
			Turn = TEXT("to your right");
		}
		TargetLine = FString::Printf(TEXT("%s   -   %d m %s"), *WaypointLabel.ToString(), Metres, Turn);
	}

	CompassRibbonText->SetText(FText::FromString(RibbonLine));
	CompassMarkerText->SetText(FText::FromString(MarkerLine));
	CompassTargetText->SetText(FText::FromString(TargetLine));
	CompassTargetText->SetVisibility(TargetLine.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
}
