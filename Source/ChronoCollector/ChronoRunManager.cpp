#include "ChronoRunManager.h"
#include "ChronoCharacter.h"
#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FSlateColorBrush& GetSolidWhiteBrush()
	{
		static FSlateColorBrush WhiteBrush(FLinearColor::White);
		return WhiteBrush;
	}
}

// ==================== UChronoOverlayWidget ====================

void UChronoOverlayWidget::ConfigureMode(EChronoOverlayMode InMode)
{
	OverlayMode = InMode;
	CurrentPage = EChronoMenuSubPage::MainRoot;
	if (DynamicPageContainer.IsValid())
	{
		DynamicPageContainer->SetContent(BuildPageContent());
	}
}

void UChronoOverlayWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	DynamicPageContainer.Reset();
	SeedTextBox.Reset();
	Super::ReleaseSlateResources(bReleaseChildren);
}

void UChronoOverlayWidget::SwitchSubPage(EChronoMenuSubPage NewPage)
{
	CurrentPage = NewPage;
	if (DynamicPageContainer.IsValid())
	{
		DynamicPageContainer->SetContent(BuildPageContent());
	}
}

TSharedRef<SWidget> UChronoOverlayWidget::MakeMenuButton(const FString& Label, TFunction<FReply()> OnClickedFn, bool bPrimaryAccent)
{
	const FLinearColor BorderTint = bPrimaryAccent
		? FLinearColor(0.95f, 0.62f, 0.16f, 1.0f)
		: FLinearColor(0.55f, 0.38f, 0.16f, 1.0f);

	const FLinearColor InnerFill = bPrimaryAccent
		? FLinearColor(0.14f, 0.09f, 0.03f, 0.98f)
		: FLinearColor(0.05f, 0.06f, 0.08f, 0.96f);

	return SNew(SBox)
		.WidthOverride(380.0f)
		.Padding(FMargin(0.0f, 6.0f))
		[
			SNew(SButton)
			.ButtonColorAndOpacity(BorderTint)
			.ContentPadding(FMargin(2.0f))
			.OnClicked_Lambda([OnClickedFn]() { return OnClickedFn ? OnClickedFn() : FReply::Handled(); })
			[
				SNew(SBorder)
				.BorderImage(&GetSolidWhiteBrush())
				.BorderBackgroundColor(InnerFill)
				.Padding(FMargin(20.0f, 12.0f))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.90f, 0.72f, 1.0f)))
				]
			]
		];
}

TSharedRef<SWidget> UChronoOverlayWidget::RebuildWidget()
{
	FLinearColor BackdropColor(0.02f, 0.03f, 0.045f, 0.97f); // Deep Steampunk Foundry Obsidian Start Screen
	FLinearColor OuterFrameColor(0.58f, 0.38f, 0.14f, 1.0f); // Burnished Brass outer frame

	if (OverlayMode == EChronoOverlayMode::GameOverBlackout)
	{
		BackdropColor = FLinearColor(0.0f, 0.0f, 0.0f, 1.0f); // 100% Solid Pitch-Black Game Over Screen
	}
	else if (OverlayMode == EChronoOverlayMode::LevelVictory)
	{
		BackdropColor = FLinearColor(0.01f, 0.03f, 0.025f, 0.92f);
		OuterFrameColor = FLinearColor(0.20f, 0.88f, 0.45f, 1.0f); // Emerald-Gold Victory trim
	}

	return SNew(SBorder)
		.BorderImage(&GetSolidWhiteBrush())
		.BorderBackgroundColor(BackdropColor)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(&GetSolidWhiteBrush())
			.BorderBackgroundColor(OuterFrameColor)
			.Padding(FMargin(2.0f))
			[
				SNew(SBorder)
				.BorderImage(&GetSolidWhiteBrush())
				.BorderBackgroundColor(FLinearColor(0.03f, 0.035f, 0.045f, 0.99f))
				.Padding(FMargin(52.0f, 40.0f))
				[
					SAssignNew(DynamicPageContainer, SBox)
					[
						BuildPageContent()
					]
				]
			]
		];
}

TSharedRef<SWidget> UChronoOverlayWidget::BuildPageContent()
{
	UWorld* World = GetWorld();
	UChronoSessionSubsystem* Session = (World && World->GetGameInstance())
		? World->GetGameInstance()->GetSubsystem<UChronoSessionSubsystem>()
		: nullptr;

	// ---------- CREDITS VIEW ----------
	if (CurrentPage == EChronoMenuSubPage::Credits)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 8)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("CHRONO COLLECTOR — CREDITS")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 28))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.68f, 0.22f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8, 0, 20)
			[
				SNew(STextBlock)
				.Justification(ETextJustify::Center)
				.Text(FText::FromString(
					TEXT("Lead Engineer, Systems Architect & Designer\n")
					TEXT("Jory Bennett\n\n")
					TEXT("SNHU GAM 495 Computer Game Development Capstone\n")
					TEXT("Built in Unreal Engine 5.5 (C++ & Slate/UMG)\n\n")
					TEXT("Systems Highlighted:\n")
					TEXT("• Multi-Zone Procedural Side-Scroller Level Architecture\n")
					TEXT("• Frustum & Distance-Culled 3D Render-Target Portals\n")
					TEXT("• Color-Synchronized Paintball Projectiles, Decals & Niagara VFX\n")
					TEXT("• Decoupled Event-Driven Tactical AI Memory & Perception")))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.86f, 0.88f, 0.92f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(TEXT("BACK"), [this]()
				{
					SwitchSubPage(EChronoMenuSubPage::MainRoot);
					return FReply::Handled();
				}, true)
			];
	}

	// ---------- LEVEL VICTORY / STAGE COMPLETE SCREEN ----------
	if (OverlayMode == EChronoOverlayMode::LevelVictory)
	{
		const int32 StageNum = Session ? Session->CurrentStageNumber : 1;
		const int32 SeedVal = Session ? Session->ActiveRunSeed : 0;

		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 6)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("VICTORY — STAGE COMPLETE")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 36))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.22f, 0.96f, 0.48f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 24)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("Stage %d Cleared  •  Expedition Seed: #%d"), StageNum, SeedVal)))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.78f, 0.46f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(TEXT("CONTINUE  (NEXT LEVEL)"), [this, Session]()
				{
					if (Session) Session->ContinueToNextLevel(GetWorld());
					return FReply::Handled();
				}, true)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(TEXT("MAIN MENU"), [this, Session]()
				{
					if (Session) Session->ReturnToMainMenu(GetWorld());
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(TEXT("QUIT"), [this]()
				{
					if (UWorld* CurWorld = GetWorld())
					{
						UGameplayStatics::SetGamePaused(CurWorld, false);
						UKismetSystemLibrary::QuitGame(CurWorld, UGameplayStatics::GetPlayerController(CurWorld, 0), EQuitPreference::Quit, false);
					}
					return FReply::Handled();
				})
			];
	}

	// ---------- PITCH-BLACK GAME OVER SCREEN ----------
	if (OverlayMode == EChronoOverlayMode::GameOverBlackout)
	{
		const int32 SeedVal = Session ? Session->ActiveRunSeed : 0;

		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 6)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("GAME OVER")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 44))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.18f, 0.14f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 24)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("Current Expedition Seed: #%d"), SeedVal)))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.62f, 0.42f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(TEXT("RETRY CURRENT LEVEL"), [this, Session]()
				{
					if (Session) Session->RetryCurrentSeedLevel(GetWorld());
					return FReply::Handled();
				}, true)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(TEXT("MAIN MENU"), [this, Session]()
				{
					if (Session) Session->ReturnToMainMenu(GetWorld());
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(TEXT("CREDITS"), [this]()
				{
					SwitchSubPage(EChronoMenuSubPage::Credits);
					return FReply::Handled();
				})
			];
	}

	// ---------- START SCREEN -> RUN SELECTION (PLAY NOW vs SEEDED RUN) ----------
	if (CurrentPage == EChronoMenuSubPage::RunSelect)
	{
		const int32 DefaultSeed = Session ? Session->ActiveRunSeed : 4950;

		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 6)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("SELECT EXPEDITION MODE")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 28))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.68f, 0.22f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 18)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Generate a fresh multi-zone run or enter a deterministic level seed")))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.72f, 0.76f, 0.82f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(TEXT("PLAY NOW  (RANDOM LEVEL SET)"), [this, Session]()
				{
					if (Session) Session->LaunchRandomRun(GetWorld());
					return FReply::Handled();
				}, true)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 18, 0, 4)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("SEEDED RUN — ENTER SEED NUMBER:")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.72f, 0.35f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 2, 0, 6)
			[
				SNew(SBox)
				.WidthOverride(380.0f)
				.HeightOverride(38.0f)
				[
					SAssignNew(SeedTextBox, SEditableTextBox)
					.Text(FText::FromString(FString::FromInt(DefaultSeed)))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
					.Justification(ETextJustify::Center)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(TEXT("LAUNCH SEEDED RUN"), [this, Session]()
				{
					int32 ParsedSeed = 4950;
					if (SeedTextBox.IsValid())
					{
						const FString Raw = SeedTextBox->GetText().ToString().TrimStartAndEnd();
						ParsedSeed = Raw.IsNumeric() ? FCString::Atoi(*Raw) : static_cast<int32>(GetTypeHash(Raw) & 0x7FFFFFFF);
						if (ParsedSeed == 0) ParsedSeed = 4950;
					}
					if (Session) Session->LaunchSeededRun(GetWorld(), ParsedSeed);
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 10, 0, 0)
			[
				MakeMenuButton(TEXT("BACK"), [this]()
				{
					SwitchSubPage(EChronoMenuSubPage::MainRoot);
					return FReply::Handled();
				})
			];
	}

	// ---------- START SCREEN -> OPTIONS ----------
	if (CurrentPage == EChronoMenuSubPage::Options && Session)
	{
		static const TCHAR* QualityNames[] = { TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH"), TEXT("EPIC") };
		static const TCHAR* WindowNames[] = { TEXT("WINDOWED"), TEXT("BORDERLESS"), TEXT("FULLSCREEN") };

		const FString VolLabel = FString::Printf(TEXT("MASTER VOLUME: %d%%"), Session->MasterVolumePercent);
		const FString QualLabel = FString::Printf(TEXT("GRAPHICS QUALITY: %s"), QualityNames[FMath::Clamp(Session->GraphicsQualityLevel, 0, 3)]);
		const FString WinLabel = FString::Printf(TEXT("DISPLAY MODE: %s"), WindowNames[FMath::Clamp(Session->WindowModeIndex, 0, 2)]);
		const FString VSyncLabel = FString::Printf(TEXT("VSYNC: %s"), Session->bVSyncEnabled ? TEXT("ENABLED") : TEXT("DISABLED"));
		const FString AimLabel = FString::Printf(TEXT("RIGHT-CLICK AIM: %s"), Session->bStopMovementWhileAiming ? TEXT("PLANT FEET (STOP)") : TEXT("MOVE WHILE AIMING"));

		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 16)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("OPTIONS")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 28))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.68f, 0.22f)))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(VolLabel, [this, Session]()
				{
					Session->MasterVolumePercent = (Session->MasterVolumePercent + 25) > 100 ? 0 : (Session->MasterVolumePercent + 25);
					Session->ApplyUserOptions(GetWorld());
					SwitchSubPage(EChronoMenuSubPage::Options);
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(QualLabel, [this, Session]()
				{
					Session->GraphicsQualityLevel = (Session->GraphicsQualityLevel + 1) % 4;
					Session->ApplyUserOptions(GetWorld());
					SwitchSubPage(EChronoMenuSubPage::Options);
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(WinLabel, [this, Session]()
				{
					Session->WindowModeIndex = (Session->WindowModeIndex + 1) % 3;
					Session->ApplyUserOptions(GetWorld());
					SwitchSubPage(EChronoMenuSubPage::Options);
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(VSyncLabel, [this, Session]()
				{
					Session->bVSyncEnabled = !Session->bVSyncEnabled;
					Session->ApplyUserOptions(GetWorld());
					SwitchSubPage(EChronoMenuSubPage::Options);
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				MakeMenuButton(AimLabel, [this, Session]()
				{
					Session->bStopMovementWhileAiming = !Session->bStopMovementWhileAiming;
					Session->ApplyUserOptions(GetWorld());
					SwitchSubPage(EChronoMenuSubPage::Options);
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 12, 0, 0)
			[
				MakeMenuButton(TEXT("APPLY & BACK"), [this, Session]()
				{
					Session->ApplyUserOptions(GetWorld());
					SwitchSubPage(EChronoMenuSubPage::MainRoot);
					return FReply::Handled();
				}, true)
			];
	}

	// ---------- START SCREEN -> MAIN TITLE ROOT ----------
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 4)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("CHRONO COLLECTOR")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 42))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.70f, 0.22f)))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 26)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("PROCEDURAL STEAMPUNK EXPEDITION")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.85f, 1.0f)))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeMenuButton(TEXT("START"), [this]()
			{
				SwitchSubPage(EChronoMenuSubPage::RunSelect);
				return FReply::Handled();
			}, true)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeMenuButton(TEXT("OPTIONS"), [this]()
			{
				SwitchSubPage(EChronoMenuSubPage::Options);
				return FReply::Handled();
			})
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeMenuButton(TEXT("CREDITS"), [this]()
			{
				SwitchSubPage(EChronoMenuSubPage::Credits);
				return FReply::Handled();
			})
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeMenuButton(TEXT("QUIT"), [this]()
			{
				if (UWorld* CurWorld = GetWorld())
				{
					UGameplayStatics::SetGamePaused(CurWorld, false);
					UKismetSystemLibrary::QuitGame(CurWorld, UGameplayStatics::GetPlayerController(CurWorld, 0), EQuitPreference::Quit, false);
				}
				return FReply::Handled();
			})
		];
}

// ==================== UChronoSessionSubsystem ====================

int32 UChronoSessionSubsystem::ResolveSeedForNextRun(bool bDefaultRandomize, int32 FallbackSeed)
{
	if (bLockSeedForNextLoad)
	{
		bLockSeedForNextLoad = false;
		return ActiveRunSeed;
	}

	if (bDefaultRandomize)
	{
		FMath::RandInit(static_cast<int32>(FPlatformTime::Cycles()));
		ActiveRunSeed = FMath::RandRange(1000, 999999);
	}
	else
	{
		ActiveRunSeed = FallbackSeed;
	}
	return ActiveRunSeed;
}

void UChronoSessionSubsystem::ApplyUserOptions(UWorld* World)
{
	if (GEngine)
	{
		if (FAudioDeviceHandle AudioDev = GEngine->GetActiveAudioDevice())
		{
			AudioDev->SetTransientPrimaryVolume(FMath::Clamp(static_cast<float>(MasterVolumePercent) / 100.0f, 0.0f, 1.0f));
		}
	}

	if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Settings->SetOverallScalabilityLevel(FMath::Clamp(GraphicsQualityLevel, 0, 3));
		Settings->SetVSyncEnabled(bVSyncEnabled);

		EWindowMode::Type WinMode = EWindowMode::WindowedFullscreen;
		if (WindowModeIndex == 0) WinMode = EWindowMode::Windowed;
		else if (WindowModeIndex == 2) WinMode = EWindowMode::Fullscreen;

		Settings->SetFullscreenMode(WinMode);
		Settings->ApplySettings(false);
	}

	if (World)
	{
		if (AChronoCharacter* Player = Cast<AChronoCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			Player->bStopMovementWhileAiming = bStopMovementWhileAiming;
		}
	}
}

void UChronoSessionSubsystem::FreezePlayerForOverlay(UWorld* World)
{
	if (!World)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	ACharacter* PlayerChar = UGameplayStatics::GetPlayerCharacter(World, 0);
	if (!PlayerChar && PC)
	{
		PlayerChar = Cast<ACharacter>(PC->GetPawn());
	}

	if (PlayerChar)
	{
		if (UCharacterMovementComponent* MoveComp = PlayerChar->GetCharacterMovement())
		{
			MoveComp->StopActiveMovement();
			MoveComp->StopMovementImmediately();
			MoveComp->DisableMovement();
		}

		if (PC)
		{
			PlayerChar->DisableInput(PC);
		}
	}

	if (PC)
	{
		PC->FlushPressedKeys();
		PC->StopMovement();
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);

		FInputModeUIOnly UIInput;
		UIInput.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(UIInput);
		PC->bShowMouseCursor = true;
	}

	UGameplayStatics::SetGamePaused(World, true);
}

void UChronoSessionSubsystem::OpenGameplayLevelClean(UWorld* World)
{
	if (!World)
	{
		return;
	}

	const FString CurrentClean = UGameplayStatics::GetCurrentLevelName(World, true);
	if (!CurrentClean.Contains(TEXT("MainMenuMap")))
	{
		ActiveGameplayLevelName = FName(*CurrentClean);
	}

	if (ActiveOverlayWidget)
	{
		ActiveOverlayWidget->RemoveFromParent();
		ActiveOverlayWidget = nullptr;
	}

	UGameplayStatics::SetGamePaused(World, false);

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
	{
		PC->ResetIgnoreMoveInput();
		PC->ResetIgnoreLookInput();
		FInputModeGameOnly GameInput;
		PC->SetInputMode(GameInput);
		PC->bShowMouseCursor = false;
	}

	const FName TargetLevel = !ActiveGameplayLevelName.IsNone()
		? ActiveGameplayLevelName
		: FName(*CurrentClean);

	UGameplayStatics::OpenLevel(World, TargetLevel);
}

void UChronoSessionSubsystem::LaunchRandomRun(UWorld* World)
{
	bShowStartMenuOnLoad = false;
	bIsSeededExpedition = false;
	CurrentStageNumber = 1;
	bLockSeedForNextLoad = false;
	OpenGameplayLevelClean(World);
}

void UChronoSessionSubsystem::LaunchSeededRun(UWorld* World, int32 CustomSeed)
{
	bShowStartMenuOnLoad = false;
	bIsSeededExpedition = true;
	CurrentStageNumber = 1;
	ActiveRunSeed = CustomSeed;
	bLockSeedForNextLoad = true;
	OpenGameplayLevelClean(World);
}

void UChronoSessionSubsystem::ContinueToNextLevel(UWorld* World)
{
	bShowStartMenuOnLoad = false;
	CurrentStageNumber = FMath::Max(1, CurrentStageNumber) + 1;

	if (bIsSeededExpedition)
	{
		// Advance deterministically so seeded multi-stage expeditions stay reproducible
		ActiveRunSeed = static_cast<int32>((static_cast<uint32>(ActiveRunSeed) * 196613u + 104729u) & 0x7FFFFFFFu);
		if (ActiveRunSeed < 1000)
		{
			ActiveRunSeed += 1000;
		}
		bLockSeedForNextLoad = true;
	}
	else
	{
		bLockSeedForNextLoad = false;
	}

	OpenGameplayLevelClean(World);
}

void UChronoSessionSubsystem::RetryCurrentSeedLevel(UWorld* World)
{
	bShowStartMenuOnLoad = false;
	bLockSeedForNextLoad = true; // Replays the exact same procedural seed!
	OpenGameplayLevelClean(World);
}

void UChronoSessionSubsystem::ReturnToMainMenu(UWorld* World)
{
	bShowStartMenuOnLoad = true;
	bLockSeedForNextLoad = false;
	OpenGameplayLevelClean(World);
}

void UChronoSessionSubsystem::ShowStartMenuOverlay(UWorld* World)
{
	if (!World)
	{
		return;
	}

	FreezePlayerForOverlay(World);

	TArray<UUserWidget*> Existing;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Existing, UUserWidget::StaticClass(), false);
	for (UUserWidget* W : Existing)
	{
		if (W && W != ActiveOverlayWidget)
		{
			W->RemoveFromParent();
		}
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	if (!PC)
	{
		return;
	}

	ActiveOverlayWidget = CreateWidget<UChronoOverlayWidget>(PC, UChronoOverlayWidget::StaticClass());
	if (ActiveOverlayWidget)
	{
		ActiveOverlayWidget->ConfigureMode(EChronoOverlayMode::StartMenu);
		ActiveOverlayWidget->AddToViewport(1000);
	}
}

void UChronoSessionSubsystem::ShowLevelVictoryOverlay(UWorld* World)
{
	if (!World)
	{
		return;
	}

	FreezePlayerForOverlay(World);

	TArray<UUserWidget*> Existing;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Existing, UUserWidget::StaticClass(), false);
	for (UUserWidget* W : Existing)
	{
		if (W && W != ActiveOverlayWidget)
		{
			W->RemoveFromParent();
		}
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	if (!PC)
	{
		return;
	}

	ActiveOverlayWidget = CreateWidget<UChronoOverlayWidget>(PC, UChronoOverlayWidget::StaticClass());
	if (ActiveOverlayWidget)
	{
		ActiveOverlayWidget->ConfigureMode(EChronoOverlayMode::LevelVictory);
		ActiveOverlayWidget->AddToViewport(1000);
	}
}

void UChronoSessionSubsystem::ShowBlackoutGameOver(UWorld* World)
{
	if (!World)
	{
		return;
	}

	FreezePlayerForOverlay(World);

	TArray<UUserWidget*> Existing;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Existing, UUserWidget::StaticClass(), false);
	for (UUserWidget* W : Existing)
	{
		if (W && W != ActiveOverlayWidget)
		{
			W->RemoveFromParent();
		}
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	if (!PC)
	{
		return;
	}

	ActiveOverlayWidget = CreateWidget<UChronoOverlayWidget>(PC, UChronoOverlayWidget::StaticClass());
	if (ActiveOverlayWidget)
	{
		ActiveOverlayWidget->ConfigureMode(EChronoOverlayMode::GameOverBlackout);
		ActiveOverlayWidget->AddToViewport(1000);
	}
}

// ==================== UChronoWorldBootSubsystem ====================

void UChronoWorldBootSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (!InWorld.IsGameWorld())
	{
		return;
	}

	InWorld.GetTimerManager().SetTimerForNextTick(this, &UChronoWorldBootSubsystem::DeferredWorldBootCheck);
}

void UChronoWorldBootSubsystem::DeferredWorldBootCheck()
{
	UWorld* World = GetWorld();
	if (!World || !World->GetGameInstance())
	{
		return;
	}

	UChronoSessionSubsystem* Session = World->GetGameInstance()->GetSubsystem<UChronoSessionSubsystem>();
	if (!Session)
	{
		return;
	}

	const FString CurrentClean = UGameplayStatics::GetCurrentLevelName(World, true);
	const bool bIsLegacyMenuMap = CurrentClean.Contains(TEXT("MainMenuMap"));
	if (!bIsLegacyMenuMap)
	{
		Session->ActiveGameplayLevelName = FName(*CurrentClean);
	}

	Session->ApplyUserOptions(World);

	if (Session->bShowStartMenuOnLoad || bIsLegacyMenuMap)
	{
		Session->ShowStartMenuOverlay(World);
	}
	else if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
	{
		UGameplayStatics::SetGamePaused(World, false);
		PC->ResetIgnoreMoveInput();
		PC->ResetIgnoreLookInput();
		if (APawn* Pawn = PC->GetPawn())
		{
			Pawn->EnableInput(PC);
		}
		FInputModeGameOnly GameInput;
		PC->SetInputMode(GameInput);
		PC->bShowMouseCursor = false;
	}
}