// Konsolenbefehle der Werkzeuge selbst:
//
//   sl.Debug.Menu                Debug-Menü auf oder zu, wie F1
//   sl.Debug.Overlay 0|1         Leistungsanzeige, ohne Zahl umschalten
//   sl.Debug.Measure 0|1         Messbetrieb: alle Debug-Anzeigen und der Rekorder aus
//   sl.Debug.Report <Text>       Fehlerbericht als ZIP in Saved/SL/Reports
//   sl.Debug.List                alle Befehle mit Hilfetext ins Log
//   sl.Input.Replay              die letzten 60 s noch einmal abspielen
//   sl.Input.Stop                Wiedergabe abbrechen
//   sl.Input.Save <Name>         Aufnahme in Saved/SL/Inputs ablegen
//   sl.Input.Load <Name>         Aufnahme von dort abspielen

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Debug/SLDebugRegistry.h"
#include "Debug/SLDebugSubsystem.h"
#include "Debug/SLInputRecorder.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SLLog.h"
#include "SLPlayerController.h"

namespace
{
	const TCHAR* const RecordingExtension = TEXT(".slinput");

	/** nullptr mit Hinweis im Log, wenn kein Spiel läuft. */
	USLDebugSubsystem* FindTools(const UWorld* World)
	{
		USLDebugSubsystem* const Tools = USLDebugSubsystem::Get(World);
		UE_CLOG(Tools == nullptr, LogSLCore, Error, TEXT("Kein laufendes Spiel. Zuerst Play druecken"));
		return Tools;
	}

	/** Ohne Angabe wird umgeschaltet. */
	bool ReadSwitch(const TArray<FString>& Args, bool bCurrent)
	{
		return Args.IsEmpty() ? !bCurrent : FCString::ToBool(*Args[0]);
	}

	void ToggleDebugMenu(UWorld* World)
	{
		if (USLDebugSubsystem* const Tools = FindTools(World))
		{
			Tools->ToggleMenu();
		}
	}

	void ShowBudgetOverlay(const TArray<FString>& Args, UWorld* World)
	{
		if (USLDebugSubsystem* const Tools = FindTools(World))
		{
			Tools->ShowOverlay(ReadSwitch(Args, Tools->IsOverlayShown()));
		}
	}

	void SetMeasureMode(const TArray<FString>& Args, UWorld* World)
	{
		if (USLDebugSubsystem* const Tools = FindTools(World))
		{
			Tools->SetMeasuring(ReadSwitch(Args, Tools->IsMeasuring()));
		}
	}

	void WriteReport(const TArray<FString>& Args, UWorld* World)
	{
		if (USLDebugSubsystem* const Tools = FindTools(World))
		{
			Tools->CreateReport(FString::Join(Args, TEXT(" ")));
		}
	}

	void ListCommands(UWorld* World)
	{
		const TArray<FSLDebugCommand> Commands = FSLDebugRegistry::Collect(World);
		for (const FSLDebugCommand& Command : Commands)
		{
			UE_LOG(LogSLCore, Display, TEXT("%s: %s"), *Command.Name, *Command.Help);
		}
		UE_LOG(LogSLCore, Display, TEXT("%d Befehle"), Commands.Num());
	}

	/** Ordner in der Eingabe entfallen, damit niemand außerhalb von Saved/SL/Inputs schreibt. */
	FString MakeRecordingFile(const TArray<FString>& Args)
	{
		const FString Name = Args.IsEmpty() ? FString(TEXT("Aufnahme")) : FPaths::MakeValidFileName(FPaths::GetBaseFilename(Args[0]));
		return USLDebugSubsystem::GetInputFolder() / Name + RecordingExtension;
	}

	void PlayRecording(USLDebugSubsystem& Tools, const UWorld& World, const FSLInputRecording& Recording)
	{
		if (ASLPlayerController* const Player = Cast<ASLPlayerController>(World.GetFirstPlayerController()))
		{
			Tools.GetRecorder().StartReplay(*Player, Recording);
		}
	}

	void ReplayInputs(UWorld* World)
	{
		if (USLDebugSubsystem* const Tools = FindTools(World))
		{
			PlayRecording(*Tools, *World, Tools->GetRecorder().GetRecording());
		}
	}

	void StopInputs(UWorld* World)
	{
		if (USLDebugSubsystem* const Tools = FindTools(World))
		{
			Tools->GetRecorder().StopReplay();
		}
	}

	void SaveInputs(const TArray<FString>& Args, UWorld* World)
	{
		const USLDebugSubsystem* const Tools = FindTools(World);
		if (Tools == nullptr)
		{
			return;
		}
		const FSLInputRecording Recording = Tools->GetRecorder().GetRecording();
		const FString File = MakeRecordingFile(Args);
		if (Recording.IsValid() && FFileHelper::SaveArrayToFile(Recording.Encode(), *File))
		{
			UE_LOG(LogSLCore, Display, TEXT("%.0f s Eingaben gespeichert: %s"), Recording.DurationSec, *File);
		}
		else
		{
			UE_LOG(LogSLCore, Error, TEXT("Aufnahme nicht gespeichert: %s"), *File);
		}
	}

	void LoadInputs(const TArray<FString>& Args, UWorld* World)
	{
		USLDebugSubsystem* const Tools = FindTools(World);
		if (Tools == nullptr)
		{
			return;
		}
		const FString File = MakeRecordingFile(Args);
		TArray<uint8> Bytes;
		FSLInputRecording Recording;
		if (FFileHelper::LoadFileToArray(Bytes, *File, FILEREAD_Silent) && FSLInputRecording::Decode(Bytes, Recording))
		{
			PlayRecording(*Tools, *World, Recording);
		}
		else
		{
			UE_LOG(LogSLCore, Error, TEXT("Keine lesbare Aufnahme: %s"), *File);
		}
	}

	TArray<FString> ReadRecordingNames(const UWorld* World)
	{
		TArray<FString> Names;
		IFileManager::Get().FindFiles(Names, *(USLDebugSubsystem::GetInputFolder() / TEXT("*") + RecordingExtension), /*Files*/ true, /*Directories*/ false);
		for (FString& Name : Names)
		{
			Name = FPaths::GetBaseFilename(Name);
		}
		return Names;
	}

	const FSLDebugPresets OverlayPresets(TEXT("sl.Debug.Overlay"), { TEXT("0"), TEXT("1") });
	const FSLDebugPresets MeasurePresets(TEXT("sl.Debug.Measure"), { TEXT("0"), TEXT("1") });
	const FSLDebugPresets LoadInputsPresets(TEXT("sl.Input.Load"), &ReadRecordingNames);

	const FAutoConsoleCommandWithWorld DebugMenuCommand(
		TEXT("sl.Debug.Menu"),
		TEXT("Debug-Menue auf oder zu, wie F1"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&ToggleDebugMenu));

	const FAutoConsoleCommandWithWorldAndArgs OverlayCommand(
		TEXT("sl.Debug.Overlay"),
		TEXT("Leistungsanzeige mit den Budgets aus Master 5: 1 an, 0 aus, ohne Zahl umschalten"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowBudgetOverlay));

	const FAutoConsoleCommandWithWorldAndArgs MeasureCommand(
		TEXT("sl.Debug.Measure"),
		TEXT("Messbetrieb: 1 schaltet Menue, Anzeige, Rekorder, Bildschirmtexte und alle Debug-Schalter aus, 0 beendet ihn"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetMeasureMode));

	const FAutoConsoleCommandWithWorldAndArgs ReportCommand(
		TEXT("sl.Debug.Report"),
		TEXT("Fehlerbericht mit Bild, Log, Ort, Spielstand und Eingaben als ZIP in Saved/SL/Reports, z. B. sl.Debug.Report Auto steckt fest"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&WriteReport));

	const FAutoConsoleCommandWithWorld ListCommand(
		TEXT("sl.Debug.List"),
		TEXT("Schreibt alle Befehle mit Hilfetext ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&ListCommands));

	const FAutoConsoleCommandWithWorld ReplayInputsCommand(
		TEXT("sl.Input.Replay"),
		TEXT("Spielt die letzten 60 s Eingaben noch einmal ab und misst die Abweichung"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&ReplayInputs));

	const FAutoConsoleCommandWithWorld StopInputsCommand(
		TEXT("sl.Input.Stop"),
		TEXT("Bricht die Wiedergabe ab"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&StopInputs));

	const FAutoConsoleCommandWithWorldAndArgs SaveInputsCommand(
		TEXT("sl.Input.Save"),
		TEXT("Speichert die letzten 60 s Eingaben unter einem Namen, z. B. sl.Input.Save Sprung"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SaveInputs));

	const FAutoConsoleCommandWithWorldAndArgs LoadInputsCommand(
		TEXT("sl.Input.Load"),
		TEXT("Spielt eine gespeicherte Aufnahme ab, z. B. sl.Input.Load Sprung"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&LoadInputs));
}

#endif
