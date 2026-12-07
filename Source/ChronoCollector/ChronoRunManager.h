#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "ChronoRunManager.generated.h"

class SBox;
class SEditableTextBox;
class SWidget;

UENUM()
enum class EChronoOverlayMode : uint8
{
	StartMenu,
	LevelVictory,
	GameOverBlackout
};

UENUM()
enum class EChronoMenuSubPage : uint8
{
	MainRoot,
	RunSelect,
	Options,
	Credits
};

UCLASS()
class CHRONOCOLLECTOR_API UChronoOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ConfigureMode(EChronoOverlayMode InMode);
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedRef<SWidget> BuildPageContent();
	TSharedRef<SWidget> MakeMenuButton(const FString& Label, TFunction<FReply()> OnClickedFn, bool bPrimaryAccent = false);

	void SwitchSubPage(EChronoMenuSubPage NewPage);

	EChronoOverlayMode OverlayMode = EChronoOverlayMode::StartMenu;
	EChronoMenuSubPage CurrentPage = EChronoMenuSubPage::MainRoot;

	TSharedPtr<SBox> DynamicPageContainer;
	TSharedPtr<SEditableTextBox> SeedTextBox;
};

UCLASS()
class CHRONOCOLLECTOR_API UChronoSessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	bool bShowStartMenuOnLoad = true;
	bool bLockSeedForNextLoad = false;
	bool bIsSeededExpedition = false;
	int32 CurrentStageNumber = 1;
	int32 ActiveRunSeed = 4950;
	FName ActiveGameplayLevelName = NAME_None;

	// Persisted Options
	int32 MasterVolumePercent = 100;
	int32 GraphicsQualityLevel = 3; // 0=Low, 1=Med, 2=High, 3=Epic
	int32 WindowModeIndex = 1;      // 0=Windowed, 1=Borderless, 2=Fullscreen
	bool bVSyncEnabled = true;
	bool bStopMovementWhileAiming = true;

	int32 ResolveSeedForNextRun(bool bDefaultRandomize, int32 FallbackSeed);
	void ApplyUserOptions(UWorld* World);

	void LaunchRandomRun(UWorld* World);
	void LaunchSeededRun(UWorld* World, int32 CustomSeed);
	void ContinueToNextLevel(UWorld* World);
	void RetryCurrentSeedLevel(UWorld* World);
	void ReturnToMainMenu(UWorld* World);

	void ShowStartMenuOverlay(UWorld* World);
	void ShowLevelVictoryOverlay(UWorld* World);
	void ShowBlackoutGameOver(UWorld* World);

private:
	void FreezePlayerForOverlay(UWorld* World);
	void OpenGameplayLevelClean(UWorld* World);

	UPROPERTY(Transient)
	TObjectPtr<UChronoOverlayWidget> ActiveOverlayWidget;
};

UCLASS()
class CHRONOCOLLECTOR_API UChronoWorldBootSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	void DeferredWorldBootCheck();
};