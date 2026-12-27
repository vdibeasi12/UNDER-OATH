#include "UI/UOHUD.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Player/UOPlayerController.h"
#include "UI/SUOHudOverlay.h"
#include "UI/SUOMainMenu.h"

void AUOHUD::BeginPlay()
{
	Super::BeginPlay();
	EnsureWidgets();
}

void AUOHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UGameViewportClient* Viewport = World->GetGameViewport())
		{
			if (Overlay.IsValid())
			{
				Viewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
			}
			if (Menu.IsValid())
			{
				Viewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
			}
		}
	}
	Overlay.Reset();
	Menu.Reset();

	Super::EndPlay(EndPlayReason);
}

void AUOHUD::EnsureWidgets()
{
	if (Overlay.IsValid() && Menu.IsValid())
	{
		return;
	}

	UWorld* World = GetWorld();
	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	if (!Viewport)
	{
		return;
	}

	if (!Overlay.IsValid())
	{
		SAssignNew(Overlay, SUOHudOverlay);
		Viewport->AddViewportWidgetContent(Overlay.ToSharedRef(), 0);
	}

	if (!Menu.IsValid())
	{
		TWeakObjectPtr<AUOPlayerController> MenuOwner = Cast<AUOPlayerController>(GetOwningPlayerController());
		SAssignNew(Menu, SUOMainMenu).OwnerController(MenuOwner);
		Menu->SetVisibility(EVisibility::Collapsed);
		Viewport->AddViewportWidgetContent(Menu.ToSharedRef(), 10);
	}
}

void AUOHUD::ShowMenu(bool bPauseMode, bool bHasSave)
{
	EnsureWidgets();
	if (Menu.IsValid())
	{
		Menu->SetMode(bPauseMode, bHasSave);
		Menu->SetVisibility(EVisibility::Visible);
	}
	if (Overlay.IsValid())
	{
		Overlay->SetVisibility(EVisibility::Collapsed);
	}
}

void AUOHUD::HideMenu()
{
	if (Menu.IsValid())
	{
		Menu->SetVisibility(EVisibility::Collapsed);
	}
	if (Overlay.IsValid())
	{
		Overlay->SetVisibility(EVisibility::HitTestInvisible);
	}
}

TSharedPtr<SWidget> AUOHUD::GetMenuWidget()
{
	EnsureWidgets();
	return Menu;
}

void AUOHUD::SetPrompt(const FText& Text)
{
	EnsureWidgets();
	if (Overlay.IsValid())
	{
		Overlay->SetPrompt(Text);
	}
}

void AUOHUD::SetObjective(const FText& Text)
{
	EnsureWidgets();
	if (Overlay.IsValid())
	{
		Overlay->SetObjective(Text);
	}
}

void AUOHUD::ShowMessage(const FText& Title, const FText& Body)
{
	EnsureWidgets();
	if (Overlay.IsValid())
	{
		Overlay->ShowMessage(Title, Body);
	}
}

void AUOHUD::HideMessage()
{
	if (Overlay.IsValid())
	{
		Overlay->HideMessage();
	}
}
