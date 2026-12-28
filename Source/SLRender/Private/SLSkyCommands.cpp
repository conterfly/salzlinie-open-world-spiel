// Konsolenbefehle sl.Sky.Set, sl.Sky.Coverage und sl.Sky.Status: Himmelsbilder ansehen, bis das Wetter (023) sie wählt.

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Data/SLDataRegistry.h"
#include "Debug/SLDebugPresets.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CString.h"
#include "SLCloudController.h"
#include "SLLog.h"
#include "SLSkyDef.h"
#include "SLSkyRig.h"

namespace
{
	ASLSkyRig* FindSkyRig(UWorld* World)
	{
		if (World != nullptr)
		{
			if (const TActorIterator<ASLSkyRig> It(World); It)
			{
				return *It;
			}
		}
		UE_LOG(LogSLRender, Error, TEXT("Die Karte hat keinen SkyRig. Im Editor hilft sl.Light.Setup"));
		return nullptr;
	}

	void LogSky(const ASLSkyRig& Rig)
	{
		const USLCloudController& Clouds = *Rig.GetClouds();
		const FSLSkyState& State = Clouds.GetState();
		const FVector ToSun = ASLSkyRig::GetDirectionTo(Rig.GetSunLight());
		const FVector2D DriftMs = Clouds.GetDriftMs();
		const double DriftDeg = FMath::RadiansToDegrees(FMath::Atan2(DriftMs.Y, DriftMs.X));
		UE_LOG(LogSLRender, Display, TEXT("Bedeckung %.0f %% | mittlere Schicht %.0f %% | obere Schicht %.0f %% | Hoehe %.0f m | Dichte %.3f je m | Regen %.0f %%%s"),
			State.Coverage01 * 100.0f, State.MiddleCoverage01 * 100.0f, State.HighCoverage01 * 100.0f, State.TowerM, State.DensityPerM, State.Rain01 * 100.0f,
			Clouds.IsBlending() ? TEXT(" | blendet noch") : TEXT(""));
		UE_LOG(LogSLRender, Display, TEXT("Sonne am Boden im Mittel %.0f %% | Zug %.0f km/h nach %.0f Grad (0 Osten, 90 Sueden) | Sicht %.0f m"),
			Clouds.GetField().GetMeanSunShare01(ToSun) * 100.0, DriftMs.Size() * 3.6, DriftDeg < 0.0 ? DriftDeg + 360.0 : DriftDeg, Clouds.GetSightM());
	}

	void RunSkySet(const TArray<FString>& Args, UWorld* World)
	{
		const ASLSkyRig* const Rig = FindSkyRig(World);
		const USLDataRegistry* const Registry = USLDataRegistry::Get(World);
		if (Rig == nullptr || Registry == nullptr)
		{
			UE_LOG(LogSLRender, Error, TEXT("sl.Sky.Set laeuft nur im Spiel"));
			return;
		}
		const bool bGoodCall = Args.Num() == 1 || (Args.Num() == 2 && Args[1].IsNumeric());
		const FName Id = bGoodCall ? FName(TEXT("Sky.") + Args[0]) : NAME_None;
		const USLSkyDef* const Sky = Registry->Contains(Id) ? Cast<USLSkyDef>(Registry->LoadNow(Id)) : nullptr;
		if (Sky == nullptr)
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Sky.Set Overcast 120. Namen wie bei sl.Weather.Set, dahinter die Dauer in Sekunden"));
			return;
		}
		Rig->GetClouds()->SetSky(Sky->State, Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : 0.0f);
		LogSky(*Rig);
	}

	void RunSkyCoverage(const TArray<FString>& Args, UWorld* World)
	{
		const ASLSkyRig* const Rig = FindSkyRig(World);
		if (Rig == nullptr)
		{
			return;
		}
		const float CoveragePct = Args.Num() == 1 && Args[0].IsNumeric() ? FCString::Atof(*Args[0]) : -1.0f;
		if (CoveragePct < 0.0f || CoveragePct > 100.0f)
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Sky.Coverage 50, in Prozent von 0 bis 100"));
			return;
		}
		FSLSkyState State = Rig->GetClouds()->GetState();
		State.Coverage01 = CoveragePct / 100.0f;
		Rig->GetClouds()->SetSky(State, 0.0f);
		LogSky(*Rig);
	}

	void RunSkyStatus(UWorld* World)
	{
		if (const ASLSkyRig* const Rig = FindSkyRig(World))
		{
			LogSky(*Rig);
		}
	}

	const FSLDebugPresets SkyPresets(TEXT("sl.Sky.Set"),
		{ TEXT("Clear"), TEXT("Fair"), TEXT("Cloudy"), TEXT("Overcast"), TEXT("Fog"), TEXT("Rain"), TEXT("Thunderstorm"), TEXT("Sandstorm") });
	const FSLDebugPresets CoveragePresets(TEXT("sl.Sky.Coverage"), { TEXT("0"), TEXT("25"), TEXT("50"), TEXT("75"), TEXT("100") });

	const FAutoConsoleCommandWithWorldAndArgs SkySetCommand(
		TEXT("sl.Sky.Set"),
		TEXT("Himmelsbild mit Dauer in Sekunden, z. B. sl.Sky.Set Overcast 120"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSkySet));

	const FAutoConsoleCommandWithWorldAndArgs CoverageCommand(
		TEXT("sl.Sky.Coverage"),
		TEXT("Bedeckung mit dichten Wolken in Prozent, z. B. sl.Sky.Coverage 50"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSkyCoverage));

	const FAutoConsoleCommandWithWorld SkyStatusCommand(
		TEXT("sl.Sky.Status"),
		TEXT("Schreibt Wolken, Licht am Boden, Zug und Sicht ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunSkyStatus));
}

#endif
