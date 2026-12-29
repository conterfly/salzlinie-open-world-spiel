// Konsolenbefehle zu den Grafikeinstellungen, bis das Menü aus Modul 098 da ist.
//
//   sl.Graphics.Status                Alle Optionen mit Stufe, Zeit und Speicher ins Log
//   sl.Graphics.Preset High           Low, Medium, High oder Ultra
//   sl.Graphics.Set Shadows Ultra     Eine Option, Namen siehe sl.Graphics.Status
//   sl.Graphics.Resolution 1920 1080  Mit sl.Graphics.Keep bestätigen, sonst gilt nach 15 s wieder die alte
//   sl.Graphics.Keep                  Behält die neue Auflösung
//   sl.Graphics.Benchmark             Misst den Rechner neu ein
//   sl.Graphics.Previews              Macht die Vorschaubilder für das Menü

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Engine/World.h"
#include "Graphics/SLGraphicsSettings.h"
#include "Graphics/SLQualityPresets.h"
#include "HAL/IConsoleManager.h"
#include "SLBenchmark.h"
#include "SLLog.h"
#include "SLPreviewShoot.h"

namespace
{
	const TCHAR* const PresetNames[] = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Ultra"), TEXT("Custom") };

	void RunGraphicsStatus()
	{
		const USLGraphicsSettings* const Settings = USLGraphicsSettings::Get();
		if (Settings == nullptr)
		{
			return;
		}
		const USLQualityPresets& Presets = Settings->GetCatalog();
		for (const FSLGraphicsOption& Option : Presets.Options)
		{
			TArray<FString> Names;
			for (const FSLGraphicsStep* const Step : Presets.GetSteps(Option.Id))
			{
				Names.Add(Step->Step.ToString());
			}
			const FName Chosen = Settings->GetStep(Option.Id);
			const FSLGraphicsStep* const Step = Presets.FindStep(Option.Id, Chosen);
			UE_LOG(LogSLRender, Display, TEXT("%-18s %-12s %5.2f ms %5.0f MB  [%s]"), *Option.Id.ToString(), *Chosen.ToString(),
				Step != nullptr ? Step->GpuMs : 0.0f, Step != nullptr ? Step->MemoryMB : 0.0f, *FString::Join(Names, TEXT(" ")));
		}
		UE_LOG(LogSLRender, Display, TEXT("Stufe %s, erwartet %.1f ms auf dem Zielsystem, geplant %.0f von %.0f MB auf %s%s%s"),
			PresetNames[static_cast<int32>(Settings->GetPreset())], Settings->GetPlannedGpuMs(), Settings->GetPlannedMemoryMB(), USLGraphicsSettings::GetCardMemoryMB(),
			*USLGraphicsSettings::GetCardName(), Settings->IsMemoryTight() ? TEXT(", zu wenig Speicher") : TEXT(""), Settings->NeedsRestart() ? TEXT(", Neustart noetig") : TEXT(""));
	}

	void RunGraphicsPreset(const TArray<FString>& Args)
	{
		USLGraphicsSettings* const Settings = USLGraphicsSettings::Get();
		for (int32 Index = 0; Settings != nullptr && Args.Num() == 1 && Index < USLQualityPresets::PresetCount; ++Index)
		{
			if (Args[0].Equals(PresetNames[Index], ESearchCase::IgnoreCase))
			{
				Settings->SetPreset(static_cast<ESLGraphicsPreset>(Index));
				Settings->ApplyChanges();
				return;
			}
		}
		UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Graphics.Preset High. Moeglich sind Low, Medium, High und Ultra"));
	}

	void RunGraphicsSet(const TArray<FString>& Args)
	{
		USLGraphicsSettings* const Settings = USLGraphicsSettings::Get();
		if (Args.Num() != 2)
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Graphics.Set Shadows Ultra. Alle Namen: sl.Graphics.Status"));
			return;
		}
		if (Settings != nullptr && Settings->SetStep(FName(*Args[0]), FName(*Args[1])))
		{
			Settings->ApplyChanges();
		}
	}

	void RunGraphicsResolution(const TArray<FString>& Args)
	{
		USLGraphicsSettings* const Settings = USLGraphicsSettings::Get();
		if (Settings == nullptr)
		{
			return;
		}
		const TArray<FIntPoint> Sizes = Settings->GetResolutions();
		const FIntPoint Wanted = Args.Num() == 2 ? FIntPoint(FCString::Atoi(*Args[0]), FCString::Atoi(*Args[1])) : FIntPoint::ZeroValue;
		if (!Sizes.Contains(Wanted))
		{
			TArray<FString> Names;
			for (const FIntPoint& Size : Sizes)
			{
				Names.Add(FString::Printf(TEXT("%d %d"), Size.X, Size.Y));
			}
			UE_LOG(LogSLRender, Warning, TEXT("Moeglich sind: %s. Randlos geht nur die Aufloesung des Monitors"), *FString::Join(Names, TEXT(", ")));
			return;
		}
		Settings->SetScreenResolution(Wanted);
		Settings->ApplyChanges();
		UE_CLOG(Settings->GetRevertSecondsLeft() > 0.0f, LogSLRender, Display,
			TEXT("Mit sl.Graphics.Keep bestaetigen, sonst gilt in %.0f s wieder die alte"), Settings->GetRevertSecondsLeft());
	}

	void RunGraphicsKeep()
	{
		if (USLGraphicsSettings* const Settings = USLGraphicsSettings::Get())
		{
			Settings->KeepVideoMode();
		}
	}

	void RunGraphicsBenchmark(UWorld* World)
	{
		USLBenchmark* const Benchmark = World != nullptr ? World->GetSubsystem<USLBenchmark>() : nullptr;
		if (Benchmark == nullptr)
		{
			UE_LOG(LogSLRender, Warning, TEXT("Die Einmessung laeuft nur im eigenstaendigen Spiel, nicht im Editor: Play > Standalone Game"));
			return;
		}
		Benchmark->Begin();
	}

	void RunGraphicsPreviews(UWorld* World)
	{
		static FSLPreviewShoot Shoot;
		if (World != nullptr)
		{
			Shoot.Begin(*World);
		}
	}

	const FAutoConsoleCommand GraphicsStatusCommand(
		TEXT("sl.Graphics.Status"),
		TEXT("Schreibt alle Grafikoptionen mit Stufe, Zeit und Speicher ins Log"),
		FConsoleCommandDelegate::CreateStatic(&RunGraphicsStatus));

	const FAutoConsoleCommand GraphicsPresetCommand(
		TEXT("sl.Graphics.Preset"),
		TEXT("Stellt eine Grafikstufe ein: Low, Medium, High oder Ultra"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&RunGraphicsPreset));

	const FAutoConsoleCommand GraphicsSetCommand(
		TEXT("sl.Graphics.Set"),
		TEXT("Stellt eine einzelne Grafikoption, z. B. sl.Graphics.Set Shadows Ultra"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&RunGraphicsSet));

	const FAutoConsoleCommand GraphicsResolutionCommand(
		TEXT("sl.Graphics.Resolution"),
		TEXT("Wechselt die Aufloesung, z. B. sl.Graphics.Resolution 1920 1080"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&RunGraphicsResolution));

	const FAutoConsoleCommand GraphicsKeepCommand(
		TEXT("sl.Graphics.Keep"),
		TEXT("Bestaetigt die neue Aufloesung"),
		FConsoleCommandDelegate::CreateStatic(&RunGraphicsKeep));

	const FAutoConsoleCommandWithWorld GraphicsBenchmarkCommand(
		TEXT("sl.Graphics.Benchmark"),
		TEXT("Misst den Rechner ein und stellt die passende Grafikstufe ein, etwa 45 s"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunGraphicsBenchmark));

	const FAutoConsoleCommandWithWorld GraphicsPreviewsCommand(
		TEXT("sl.Graphics.Previews"),
		TEXT("Macht die Vorschaubilder des Grafikmenues aus der Szene vor der Kamera"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunGraphicsPreviews));

	const FSLDebugPresets GraphicsPresetValues(TEXT("sl.Graphics.Preset"), { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Ultra") });
	const FSLDebugPresets GraphicsSetValues(TEXT("sl.Graphics.Set"),
		{ TEXT("RayTracing Off"), TEXT("RayTracing On"), TEXT("RenderScale Performance"), TEXT("RenderScale Quality"), TEXT("DynamicResolution Off") });
}

#endif
