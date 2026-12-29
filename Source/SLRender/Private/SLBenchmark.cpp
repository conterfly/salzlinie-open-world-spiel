#include "SLBenchmark.h"

#include "Camera/CameraActor.h"
#include "CoreGlobals.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Graphics/SLGraphicsSettings.h"
#include "Graphics/SLQualityPresets.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/SLStreaming.h"
#include "Interfaces/SLWeather.h"
#include "Misc/App.h"
#include "Perf/SLPerfRoute.h"
#include "Perf/SLPerfRouteActor.h"
#include "Perf/SLTimingScope.h"
#include "Save/SLSaveSubsystem.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLRenderCsv.h"
#include "SLServices.h"
#include "SLWorldClockSubsystem.h"
#include "Stats/Stats.h"

namespace
{
	/** Dauer der Meldung, solange Modul 097 noch keine Anzeige hat. */
	constexpr float NoticeSec = 8.0f;

	/** Zeit, in der das Wetter nach der Einmessung in seine eigene Folge zurückfindet. */
	constexpr float WeatherBackSec = 0.0f;
}

bool USLBenchmark::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game;
}

TStatId USLBenchmark::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLBenchmark, STATGROUP_Tickables);
}

void USLBenchmark::Deinitialize()
{
	Cancel();
	Super::Deinitialize();
}

bool USLBenchmark::ShouldStart() const
{
	const APlayerController* const Player = GetWorld()->GetFirstPlayerController();
	if (Player == nullptr || Player->GetPawn() == nullptr)
	{
		return false;
	}
	const USLGraphicsSettings* const Chosen = USLGraphicsSettings::Get();
	return Chosen != nullptr && Chosen->NeedsBenchmark() && USLServices::Find<ISLStreaming>(this)->IsReady(Player->GetPawn()->GetActorLocation());
}

void USLBenchmark::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!IsRunning())
	{
		// Tests und Messläufe stellen ihre Einstellungen selbst.
		if (!bWasTried && FApp::CanEverRender() && !FApp::IsUnattended() && !GIsAutomationTesting && ShouldStart())
		{
			bWasTried = true;
			Begin();
		}
		return;
	}
	SL_TIMING_SCOPE(SLRender, Benchmark, Gameplay);
	const USLQualityPresets& Presets = Settings->GetCatalog();
	const FSLBenchmarkScene& Scene = Presets.Scenes[SceneOrder[SceneNumber]];
	const USLPerfRoute* const Route = USLPerfRoute::Load();
	const double NowSec = FPlatformTime::Seconds();
	const double SceneNowSec = NowSec - SceneStartSec;
	const double RideSec = SceneNowSec - Presets.SceneWarmUpSec;
	if (Route == nullptr || Path == nullptr || Camera == nullptr || NowSec - StartSec > Presets.MaxBenchmarkSec)
	{
		UE_LOG(LogSLRender, Warning, TEXT("Die Einmessung endet vorzeitig nach %.0f s"), NowSec - StartSec);
		Finish();
		return;
	}
	if (RideSec >= Presets.SceneSec)
	{
		FinishScene(NowSec);
		return;
	}

	// Vor der Messung fährt die Kamera die Strecke einmal schnell rückwärts ab. So sind Shader und Texturen da, bevor es zählt.
	const double PathSec = RideSec >= 0.0 ? RideSec : -RideSec / FMath::Max(Presets.SceneWarmUpSec, UE_SMALL_NUMBER) * Presets.SceneSec;
	const FTransform View = Path->GetCamera(FMath::Frac(Scene.RouteStart01 + PathSec / Route->LapSec));
	Camera->SetActorLocationAndRotation(View.GetLocation(), View.Rotator());
	if (RideSec >= 0.0)
	{
		GpuTimesMs.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		FrameTimesMs.Add(FApp::GetDeltaTime() * 1000.0);
	}
}

bool USLBenchmark::Begin()
{
	UWorld& World = *GetWorld();
	APlayerController* const Player = World.GetFirstPlayerController();
	USLPerfRoute* const Route = USLPerfRoute::Load();
	Settings = USLGraphicsSettings::Get();
	if (IsRunning() || Player == nullptr || Route == nullptr || Settings == nullptr || Settings->GetCatalog().Scenes.IsEmpty() || GDynamicRHI == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("Keine Einmessung: Sie laeuft schon, oder Spieler, Grafikkarte, DA_PerfRoute_M1 oder DA_QualityPresets fehlen"));
		return false;
	}
	Path = World.SpawnActor<ASLPerfRouteActor>();
	Camera = World.SpawnActor<ACameraActor>();
	if (Path == nullptr || Camera == nullptr || !Path->SetRoute(*Route))
	{
		UE_LOG(LogSLRender, Warning, TEXT("Keine Einmessung: Die Messroute ist leer"));
		Restore();
		return false;
	}

	OldChoices = Settings->GetChoices();
	Picker = MakeUnique<FSLBenchmarkPicker>(Settings->GetCatalog(), OldChoices, Settings->GetScreenPixelCount());
	SceneOrder = FSLBenchmarkPicker::GetSceneOrder(Settings->GetCatalog());
	OldView = Player->GetViewTarget();
	Player->SetViewTarget(Camera);
	Player->SetIgnoreMoveInput(true);
	Player->SetIgnoreLookInput(true);
	if (USLWorldClockSubsystem* const Clock = World.GetSubsystem<USLWorldClockSubsystem>())
	{
		OldClock.Reset();
		FMemoryWriter Writer(OldClock);
		Clock->WriteSave(Writer);
	}
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		// Ein Spielstand mit der Uhrzeit der Messung wäre falsch.
		Save->AddLock(ESLSaveLock::Cinematic, *this);
	}
	const FText Notice = NSLOCTEXT("SLGraphics", "BenchmarkStart", "Das Spiel misst deinen Rechner ein. Das dauert {0} Sekunden.");
	ShowMessage(FText::Format(Notice, FMath::CeilToInt32(Settings->GetCatalog().MaxBenchmarkSec)));
	UE_LOG(LogSLRender, Display, TEXT("Einmessung auf %s, %.0f MB, %.1f Mio. Bildpunkte"),
		*USLGraphicsSettings::GetCardName(), USLGraphicsSettings::GetCardMemoryMB(), Settings->GetScreenPixelCount() / 1.0e6);

	SceneNumber = 0;
	ScenePreset = ESLGraphicsPreset::High;
	StartSec = FPlatformTime::Seconds();
	BeginScene(StartSec);
	return true;
}

void USLBenchmark::BeginScene(double NowSec)
{
	const FSLBenchmarkScene& Scene = Settings->GetCatalog().Scenes[SceneOrder[SceneNumber]];
	Settings->TryChoices(MakeTestChoices(ScenePreset));
	if (USLWorldClockSubsystem* const Clock = GetWorld()->GetSubsystem<USLWorldClockSubsystem>())
	{
		Clock->AdvanceToHour(Scene.StartHour);
	}
	USLServices::Find<ISLWeather>(this)->RequestWeather(Scene.Weather, /*TransitionSec*/ 0.0f);
	GpuTimesMs.Reset();
	FrameTimesMs.Reset();
	SceneStartSec = NowSec;
}

void USLBenchmark::FinishScene(double NowSec)
{
	const int32 Scene = SceneOrder[SceneNumber];
	const int32 FrameCount = GpuTimesMs.Num();
	double SumMs = 0.0;
	for (const double TimeMs : GpuTimesMs)
	{
		SumMs += TimeMs;
	}
	const double GpuMs = GetPercentileMs(GpuTimesMs);
	const double FrameMs = GetPercentileMs(FrameTimesMs);
	UE_LOG(LogSLRender, Display, TEXT("Szene %s, Stufe %d: Grafikkarte im Mittel %.1f ms, 99 von 100 Bildern unter %.1f ms, ganzes Bild unter %.1f ms"),
		*Settings->GetCatalog().Scenes[Scene].Name.ToString(), static_cast<int32>(ScenePreset), SumMs / FMath::Max(FrameCount, 1), GpuMs, FrameMs);

	// Die Zeit der Grafikkarte entscheidet. Bremst der Prozessor, hilft auch die niedrigste Stufe nicht.
	UE_CLOG(FrameMs > Settings->GetCatalog().TargetPercentileMs && GpuMs < FrameMs / 2.0, LogSLRender, Display, TEXT("Hier bremst der Prozessor, nicht die Grafikkarte"));
	if (GpuMs <= 0.0)
	{
		UE_LOG(LogSLRender, Warning, TEXT("Die Grafikkarte liefert keine Zeiten, es bleibt bei der bisherigen Einstellung"));
		Cancel();
		return;
	}
	Picker->Add(ScenePreset, Scene, GpuMs);
	ScenePreset = Picker->GetNextPreset();
	++SceneNumber;
	if (SceneNumber < SceneOrder.Num())
	{
		BeginScene(NowSec);
	}
	else
	{
		Finish();
	}
}

void USLBenchmark::Finish()
{
	const ESLGraphicsPreset Best = Picker->GetBest();
	USLGraphicsSettings* const Chosen = Settings;
	Restore();
	Chosen->FinishBenchmark(Best);
	const FText Names[] =
	{
		NSLOCTEXT("SLGraphics", "PresetLow", "Niedrig"), NSLOCTEXT("SLGraphics", "PresetMedium", "Mittel"),
		NSLOCTEXT("SLGraphics", "PresetHigh", "Hoch"), NSLOCTEXT("SLGraphics", "PresetUltra", "Ultra")
	};
	static_assert(UE_ARRAY_COUNT(Names) == USLQualityPresets::PresetCount);
	ShowMessage(FText::Format(NSLOCTEXT("SLGraphics", "BenchmarkDone", "Eingemessen: Grafikstufe {0}. Du kannst sie im Men\u00FC \u00E4ndern."), Names[static_cast<int32>(Best)]));
	UE_LOG(LogSLRender, Display, TEXT("Einmessung fertig nach %.0f s: Stufe %d"), FPlatformTime::Seconds() - StartSec, static_cast<int32>(Best));
}

void USLBenchmark::Cancel()
{
	if (IsRunning())
	{
		Restore();
	}
}

void USLBenchmark::Restore()
{
	if (IsRunning())
	{
		Settings->TryChoices(OldChoices);
		if (USLWorldClockSubsystem* const Clock = GetWorld()->GetSubsystem<USLWorldClockSubsystem>(); Clock != nullptr && !OldClock.IsEmpty())
		{
			FMemoryReader Reader(OldClock);
			Clock->ReadSave(Reader, /*Version*/ 1);
		}
		USLServices::Find<ISLWeather>(this)->ReleaseWeather(WeatherBackSec);
		if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
		{
			Save->RemoveLock(ESLSaveLock::Cinematic, *this);
		}
		if (APlayerController* const Player = GetWorld()->GetFirstPlayerController())
		{
			Player->SetIgnoreMoveInput(false);
			Player->SetIgnoreLookInput(false);
			AActor* const Target = OldView.IsValid() ? OldView.Get() : Player->GetPawn();
			Player->SetViewTarget(Target != nullptr ? Target : Player);
		}
	}
	Picker.Reset();
	if (Path != nullptr)
	{
		Path->Destroy();
		Path = nullptr;
	}
	if (Camera != nullptr)
	{
		Camera->Destroy();
		Camera = nullptr;
	}
}

TMap<FName, FName> USLBenchmark::MakeTestChoices(ESLGraphicsPreset Preset) const
{
	const USLQualityPresets& Presets = Settings->GetCatalog();
	TMap<FName, FName> TestChoices = OldChoices;
	Presets.SetPreset(Preset, TestChoices);
	for (const ESLGraphicsKind Kind : { ESLGraphicsKind::VSync, ESLGraphicsKind::FrameLimit, ESLGraphicsKind::DynamicResolution })
	{
		const FSLGraphicsOption* const Option = Presets.FindOption(Kind);
		for (const FSLGraphicsStep* const Step : Presets.GetSteps(Option != nullptr ? Option->Id : NAME_None))
		{
			if (Step->SettingNumber <= 0.0f)
			{
				TestChoices.Add(Option->Id, Step->Step);
			}
		}
	}
	return TestChoices;
}

float USLBenchmark::GetProgress01() const
{
	if (!IsRunning())
	{
		return 0.0f;
	}
	const USLQualityPresets& Presets = Settings->GetCatalog();
	const double SceneSec = Presets.SceneSec + Presets.SceneWarmUpSec;
	const double DoneSec = SceneNumber * SceneSec + FMath::Min(FPlatformTime::Seconds() - SceneStartSec, SceneSec);
	return static_cast<float>(FMath::Clamp(DoneSec / (SceneOrder.Num() * SceneSec), 0.0, 1.0));
}

double USLBenchmark::GetPercentileMs(TArray<double>& TimesMs)
{
	constexpr double Share01 = 0.99;
	if (TimesMs.IsEmpty())
	{
		return 0.0;
	}
	TimesMs.Sort();
	return TimesMs[FMath::Clamp(FMath::CeilToInt32(TimesMs.Num() * Share01) - 1, 0, TimesMs.Num() - 1)];
}

void USLBenchmark::ShowMessage(const FText& Text) const
{
	FSLMessagePayload Payload;
	Payload.Text = Text;
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		Bus->BroadcastStruct(SLTags::Event_UI_Message, Payload);
	}
#if WITH_SL_DEBUG
	// Solange Modul 097 noch nichts anzeigt.
	if (GEngine != nullptr)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, NoticeSec, FColor::Yellow, Text.ToString());
	}
#endif
}
