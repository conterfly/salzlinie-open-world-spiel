#include "Debug/SLDebugSubsystem.h"

#include "SLGameInstanceLookup.h"

#if WITH_SL_DEBUG

#include "CoreGlobals.h"
#include "Debug/SLBudgetOverlay.h"
#include "Debug/SLCheatExtension.h"
#include "Debug/SLDebugInputProcessor.h"
#include "Debug/SLDebugMenuModel.h"
#include "Debug/SLDebugRegistry.h"
#include "Debug/SLDebugTeleports.h"
#include "Debug/SLInputRecorder.h"
#include "Debug/SSLBudgetPanel.h"
#include "Debug/SSLDebugMenu.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CheatManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Perf/SLPerfBudgets.h"
#include "Perf/SLTimingScope.h"
#include "SLCoreCsv.h"
#include "SLLog.h"
#include "SLPlayerController.h"

namespace
{
	/** Über der Spieloberfläche, das Menü über der Anzeige. */
	constexpr int32 PanelOrder = 900;
	constexpr int32 MenuOrder = 1000;
}

USLDebugSubsystem::USLDebugSubsystem() = default;

USLDebugSubsystem* USLDebugSubsystem::Get(const UObject* WorldContext)
{
	const UGameInstance* const Game = SLCore::FindGameInstance(WorldContext);
	return Game != nullptr ? Game->GetSubsystem<USLDebugSubsystem>() : nullptr;
}

bool USLDebugSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return true;
}

void USLDebugSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Teleports = TeleportsAsset.LoadSynchronous();
	if (Teleports == nullptr)
	{
		UE_LOG(LogSLCore, Display, TEXT("Keine Orte zum Springen. Tools/CreateAssets.ps1 legt DA_DebugTeleports an"));
		Teleports = GetDefault<USLDebugTeleports>();
	}
	Recorder = NewObject<USLInputRecorder>(this);

	// Ein Ticker statt Tick: Anzeige, Rekorder und Teleport laufen auch in der Pause weiter.
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &USLDebugSubsystem::HandleTicker));
	CheatHandle = UCheatManager::RegisterForOnCheatManagerCreated(FOnCheatManagerCreated::FDelegate::CreateUObject(this, &USLDebugSubsystem::HandleCheatManager));

	if (FSlateApplication::IsInitialized() && FApp::CanEverRender())
	{
		InputProcessor = MakeShared<FSLDebugInputProcessor>([WeakThis = TWeakObjectPtr<USLDebugSubsystem>(this)]()
		{
			if (USLDebugSubsystem* const Self = WeakThis.Get())
			{
				Self->ToggleMenu();
			}
		});
		FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor);
	}
}

void USLDebugSubsystem::Deinitialize()
{
	CloseMenu();
	ShowOverlay(false);
	if (InputProcessor.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
	}
	InputProcessor.Reset();
	UCheatManager::UnregisterFromOnCheatManagerCreated(CheatHandle);
	FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
	Recorder->StopReplay();
	if (ASLPlayerController* const Player = RecordedPlayer.Get())
	{
		Player->SetInputRecorder(nullptr);
	}
	RecordedPlayer.Reset();
	Super::Deinitialize();
}

bool USLDebugSubsystem::HandleTicker(float DeltaSec)
{
	SL_TIMING_SCOPE(SLCore, DebugTools, UiAudio);
	const double NowSec = FPlatformTime::Seconds();
	AttachRecorder();
	if (Teleporter.IsWaiting())
	{
		Teleporter.Update(NowSec);
	}
	if (Report.IsBusy() && Report.Update(NowSec) && !Report.GetFile().IsEmpty())
	{
		FPlatformApplicationMisc::ClipboardCopy(*Report.GetFile());
	}
	// Während einer Aufnahme gehören die Zeitzähler dem CSV Profiler, die Anzeige steht dann still.
	if (!BudgetCsv.Update() && Overlay.IsValid() && Overlay->Update(NowSec, GFrameCounter) && Panel.IsValid())
	{
		Panel->SetRows(Overlay->GetRows());
	}
	return true;
}

void USLDebugSubsystem::AttachRecorder()
{
	const UWorld* const World = GetGameInstance()->GetWorld();
	ASLPlayerController* const Player = World != nullptr ? Cast<ASLPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (Player == RecordedPlayer.Get() && (Player == nullptr || bMeasuring || Recorder->IsRecording() || Recorder->IsReplaying()))
	{
		return;
	}
	if (ASLPlayerController* const Old = RecordedPlayer.Get())
	{
		Old->SetInputRecorder(nullptr);
	}
	RecordedPlayer = Player;
	if (Player != nullptr && !bMeasuring)
	{
		Player->SetInputRecorder(Recorder);
		Recorder->StartRecording(*Player);
	}
}

void USLDebugSubsystem::HandleCheatManager(UCheatManager* CheatManager)
{
	if (CheatManager != nullptr && SLCore::FindGameInstance(CheatManager) == GetGameInstance())
	{
		CheatManager->AddCheatManagerExtension(NewObject<USLCheatExtension>(CheatManager));
	}
}

TArray<FString> USLDebugSubsystem::RunCommand(const FString& Line)
{
	TArray<FString> Lines;
	if (FSLDebugRegistry::Run(GetGameInstance()->GetWorld(), Line, Lines))
	{
		FSLDebugMenuModel::AddRecent(Line);
	}
	return Lines;
}

void USLDebugSubsystem::ToggleMenu()
{
	if (Menu.IsValid())
	{
		CloseMenu();
	}
	else
	{
		OpenMenu();
	}
}

void USLDebugSubsystem::OpenMenu()
{
	UGameViewportClient* const Viewport = GetGameInstance()->GetGameViewportClient();
	UWorld* const World = GetGameInstance()->GetWorld();
	APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	if (Viewport == nullptr || Player == nullptr || bMeasuring)
	{
		return;
	}
	Menu = SNew(SSLDebugMenu, FSLDebugRegistry::Collect(World))
		.OnRun(FSLRunDebugLine::CreateUObject(this, &USLDebugSubsystem::RunCommand))
		.OnReport(FSLReportBug::CreateWeakLambda(this, [this](const FString& Description) { CreateReport(Description); }))
		.OnClose(FSimpleDelegate::CreateUObject(this, &USLDebugSubsystem::CloseMenu));
	Viewport->AddViewportWidgetContent(Menu.ToSharedRef(), MenuOrder);

	// Gedrückte Tasten loslassen, sonst läuft die Figur hinter dem Menü weiter.
	Player->FlushPressedKeys();
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Menu->GetFocusTarget());
	Player->SetInputMode(Mode);
	Player->SetShowMouseCursor(true);
}

void USLDebugSubsystem::CloseMenu()
{
	if (!Menu.IsValid())
	{
		return;
	}
	if (UGameViewportClient* const Viewport = GetGameInstance()->GetGameViewportClient())
	{
		Viewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
	}
	Menu.Reset();
	const UWorld* const World = GetGameInstance()->GetWorld();
	if (APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr)
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
}

void USLDebugSubsystem::ShowOverlay(bool bShow)
{
	if (bShow == Overlay.IsValid() || (bShow && bMeasuring))
	{
		return;
	}
	UGameViewportClient* const Viewport = GetGameInstance()->GetGameViewportClient();
	if (bShow)
	{
		Overlay = MakeShared<FSLBudgetOverlay>(*USLPerfBudgets::Load());
		if (Viewport != nullptr)
		{
			Panel = SNew(SSLBudgetPanel);
			Viewport->AddViewportWidgetContent(Panel.ToSharedRef(), PanelOrder);
		}
		return;
	}
	if (Viewport != nullptr && Panel.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(Panel.ToSharedRef());
	}
	Panel.Reset();
	Overlay.Reset();
}

void USLDebugSubsystem::SetMeasuring(bool bInMeasuring)
{
	if (bInMeasuring == bMeasuring)
	{
		return;
	}
	if (bInMeasuring)
	{
		CloseMenu();
		ShowOverlay(false);
		for (const FSLDebugCommand& Command : FSLDebugRegistry::Collect(nullptr))
		{
			IConsoleVariable* const Variable = Command.bVariable && Command.Name.EndsWith(TEXT("Debug")) ? IConsoleManager::Get().FindConsoleVariable(*Command.Name) : nullptr;
			if (Variable != nullptr)
			{
				Variable->Set(0, ECVF_SetByConsole);
			}
		}
		Recorder->StopReplay();
		Recorder->StopRecording();
		if (ASLPlayerController* const Player = RecordedPlayer.Get())
		{
			Player->SetInputRecorder(nullptr);
		}
	}
	bMeasuring = bInMeasuring;
	if (!bMeasuring)
	{
		// AttachRecorder beginnt damit im nächsten Bild eine neue Aufnahme.
		RecordedPlayer.Reset();
	}
	GAreScreenMessagesEnabled = !bMeasuring;
	UE_LOG(LogSLCore, Display, TEXT("Messbetrieb %s"), bMeasuring ? TEXT("an, alle Debug-Anzeigen sind aus") : TEXT("aus"));
}

FName USLDebugSubsystem::GetMapName() const
{
	const UWorld* const World = GetGameInstance()->GetWorld();
	return World != nullptr ? FName(*FPackageName::GetShortName(UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()))) : NAME_None;
}

void USLDebugSubsystem::TeleportTo(const FVector& Location, const FRotator& View)
{
	if (UWorld* const World = GetGameInstance()->GetWorld())
	{
		Teleporter.Start(*World, Location, View);
	}
}

bool USLDebugSubsystem::CreateReport(const FString& Description)
{
	CloseMenu();
	FSLBugReport::FInput Input;
	Input.Description = Description;
	Input.RecentCommands = FSLDebugMenuModel::GetRecent();
	const FSLInputRecording Recording = Recorder->GetRecording();
	if (Recording.IsValid())
	{
		Input.Inputs = Recording.Encode();
	}
	return Report.Start(*GetGameInstance(), MoveTemp(Input));
}

FString USLDebugSubsystem::GetInputFolder()
{
	return FPaths::ProjectSavedDir() / TEXT("SL/Inputs");
}

#else

// Im Shipping-Build bleibt nur die leere Hülle, weil Unreal Header Tool die Klasse kennt.

USLDebugSubsystem::USLDebugSubsystem() = default;

USLDebugSubsystem* USLDebugSubsystem::Get(const UObject* WorldContext)
{
	return nullptr;
}

bool USLDebugSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return false;
}

void USLDebugSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void USLDebugSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

#endif
