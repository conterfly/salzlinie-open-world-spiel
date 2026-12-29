// Konsolenbefehle sl.Wetness.Set und sl.Wetness.Status. sl.Wetness.Debug steht in SLWetnessSubsystem.cpp.

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "SLLog.h"
#include "SLWetnessSubsystem.h"

namespace
{
	USLWetnessSubsystem* FindWetness(UWorld* World)
	{
		USLWetnessSubsystem* const Wetness = World != nullptr ? World->GetSubsystem<USLWetnessSubsystem>() : nullptr;
		if (Wetness == nullptr)
		{
			UE_LOG(LogSLRender, Error, TEXT("Naesse gibt es nur im Spiel. Zuerst Play druecken"));
		}
		return Wetness;
	}

	void LogWetness(const USLWetnessSubsystem& Wetness)
	{
		const FSLWaterAccounts& Balance = Wetness.GetBalance();
		const FSLSunExposure Shade = { 0.0, 0.0, 0.0 };
		UE_LOG(LogSLRender, Display, TEXT("Nass in der Sonne %.0f %%, im Schatten %.0f %%, Pfuetzen %.0f %%, Boden %.1f mm, im Schatten %.1f mm, Duerre %.0f %%, Zellen offen %d"),
			100.0 * Balance.GetWet01(), 100.0 * Balance.GetWet01(Shade), 100.0 * Balance.GetFill01(), Balance.GetSoilMm(), Balance.GetSoilMm(Shade),
			100.0 * Balance.GetDrought01(), Wetness.GetRoofs().GetOpenCount());
	}

	void RunWetnessSet(const TArray<FString>& Args, UWorld* World)
	{
		USLWetnessSubsystem* const Wetness = FindWetness(World);
		if (Wetness == nullptr)
		{
			return;
		}
		if (Args.Num() != 2 || !Args[0].IsNumeric() || !Args[1].IsNumeric())
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Wetness.Set 100 50, erst Naesse, dann Pfuetzen, je 0 bis 100"));
			return;
		}
		Wetness->SetWater(FCString::Atod(*Args[0]) / 100.0, FCString::Atod(*Args[1]) / 100.0);
		LogWetness(*Wetness);
	}

	void RunWetnessStatus(UWorld* World)
	{
		if (const USLWetnessSubsystem* const Wetness = FindWetness(World))
		{
			LogWetness(*Wetness);
		}
	}

	const FSLDebugPresets WetnessPresets(TEXT("sl.Wetness.Set"), { TEXT("0 0"), TEXT("50 0"), TEXT("100 50"), TEXT("100 100") });

	const FAutoConsoleCommandWithWorldAndArgs WetnessSetCommand(
		TEXT("sl.Wetness.Set"),
		TEXT("Naesse und Pfuetzen in Prozent, z. B. sl.Wetness.Set 100 50. Danach rechnet das Wetter weiter"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunWetnessSet));

	const FAutoConsoleCommandWithWorld WetnessStatusCommand(
		TEXT("sl.Wetness.Status"),
		TEXT("Schreibt Naesse, Pfuetzen, Bodenwasser und Duerre ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunWetnessStatus));
}

#endif
