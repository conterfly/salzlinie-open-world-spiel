// Konsolenbefehle der Weltuhr zum Testen: sl.Time.Set <Stunde> und sl.Time.Scale <Faktor>.

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "SLLog.h"
#include "SLWorldClockSubsystem.h"

namespace
{
	/** Uhr und Zahl aus der Eingabe. nullptr mit Hinweis im Log, wenn etwas davon fehlt. */
	USLWorldClockSubsystem* ReadInput(const TArray<FString>& Args, UWorld* World, double Max, double& OutValue)
	{
		OutValue = Args.Num() == 1 && Args[0].IsNumeric() ? FCString::Atod(*Args[0]) : -1.0;
		if (OutValue < 0.0 || OutValue > Max)
		{
			UE_LOG(LogSLCore, Error, TEXT("Eine Zahl von 0 bis %.0f angeben, mit Punkt statt Komma"), Max);
			return nullptr;
		}
		USLWorldClockSubsystem* const Clock = World != nullptr ? World->GetSubsystem<USLWorldClockSubsystem>() : nullptr;
		if (Clock == nullptr)
		{
			UE_LOG(LogSLCore, Error, TEXT("Die Weltuhr laeuft nur im Spiel. Zuerst Play druecken"));
		}
		return Clock;
	}

	void SetTime(const TArray<FString>& Args, UWorld* World)
	{
		double Hour = 0.0;
		if (USLWorldClockSubsystem* const Clock = ReadInput(Args, World, 24.0, Hour))
		{
			Clock->AdvanceToHour(Hour);
			UE_LOG(LogSLCore, Display, TEXT("Spieltag %d, %.2f Uhr"), Clock->GetGameDay(), Clock->GetGameHour());
		}
	}

	void SetScale(const TArray<FString>& Args, UWorld* World)
	{
		double Scale = 0.0;
		if (USLWorldClockSubsystem* const Clock = ReadInput(Args, World, USLWorldClockSubsystem::MaxTimeScale, Scale))
		{
			Clock->SetTimeScale(static_cast<float>(Scale));
			UE_LOG(LogSLCore, Display, TEXT("Zeitfaktor %.2f"), Scale);
		}
	}

	const FSLDebugPresets HourPresets(TEXT("sl.Time.Set"), { TEXT("6"), TEXT("9"), TEXT("12"), TEXT("18"), TEXT("21"), TEXT("0") });
	const FSLDebugPresets ScalePresets(TEXT("sl.Time.Scale"), { TEXT("0"), TEXT("1"), TEXT("10"), TEXT("60") });

	const FAutoConsoleCommandWithWorldAndArgs SetCommand(
		TEXT("sl.Time.Set"),
		TEXT("Spult die Weltuhr zur naechsten passenden Uhrzeit vor, z. B. sl.Time.Set 21.5"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetTime));

	const FAutoConsoleCommandWithWorldAndArgs ScaleCommand(
		TEXT("sl.Time.Scale"),
		TEXT("Zeitfaktor von 0 (Stillstand) bis 60 (Zeitraffer, 48 s je Spieltag)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetScale));
}

#endif
