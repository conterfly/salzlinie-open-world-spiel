#include "Graphics/SLGraphicsSettings.h"

#include "ComponentRecreateRenderStateContext.h"
#include "Containers/Ticker.h"
#include "CoreGlobals.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Graphics/SLQualityPresets.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "RHI.h"
#include "RHIGlobals.h"
#include "RHIStats.h"
#include "Scalability.h"
#include "SLLog.h"

namespace
{
	constexpr double GraphicsBytesPerMB = 1024.0 * 1024.0;

	/** nullptr, wenn der Name keine Skalierungsgruppe ist. Die Hochrechnung läuft über ESLGraphicsKind::RenderScale. */
	int32* FindScalabilityGroup(Scalability::FQualityLevels& Levels, const FString& Name)
	{
		struct FGroup
		{
			const TCHAR* Name;
			int32 Scalability::FQualityLevels::* Level;
		};
		static const FGroup Groups[] =
		{
			{ TEXT("sg.ViewDistanceQuality"), &Scalability::FQualityLevels::ViewDistanceQuality },
			{ TEXT("sg.AntiAliasingQuality"), &Scalability::FQualityLevels::AntiAliasingQuality },
			{ TEXT("sg.ShadowQuality"), &Scalability::FQualityLevels::ShadowQuality },
			{ TEXT("sg.GlobalIlluminationQuality"), &Scalability::FQualityLevels::GlobalIlluminationQuality },
			{ TEXT("sg.ReflectionQuality"), &Scalability::FQualityLevels::ReflectionQuality },
			{ TEXT("sg.PostProcessQuality"), &Scalability::FQualityLevels::PostProcessQuality },
			{ TEXT("sg.TextureQuality"), &Scalability::FQualityLevels::TextureQuality },
			{ TEXT("sg.EffectsQuality"), &Scalability::FQualityLevels::EffectsQuality },
			{ TEXT("sg.FoliageQuality"), &Scalability::FQualityLevels::FoliageQuality },
			{ TEXT("sg.ShadingQuality"), &Scalability::FQualityLevels::ShadingQuality },
			{ TEXT("sg.LandscapeQuality"), &Scalability::FQualityLevels::LandscapeQuality }
		};
		for (const FGroup& Group : Groups)
		{
			if (Name == Group.Name)
			{
				return &(Levels.*Group.Level);
			}
		}
		return nullptr;
	}
}

USLGraphicsSettings* USLGraphicsSettings::Get()
{
	auto* const Settings = Cast<USLGraphicsSettings>(UGameUserSettings::GetGameUserSettings());
	UE_CLOG(Settings == nullptr, LogSLCore, Error, TEXT("USLGraphicsSettings ist nicht aktiv, siehe GameUserSettingsClassName in Config/DefaultEngine.ini"));
	return Settings;
}

FSLGraphicsApplied& USLGraphicsSettings::OnApplied()
{
	static FSLGraphicsApplied Applied;
	return Applied;
}

FString USLGraphicsSettings::GetCardName()
{
	return GRHIAdapterName;
}

double USLGraphicsSettings::GetCardMemoryMB()
{
	FTextureMemoryStats Stats;
	if (GDynamicRHI != nullptr)
	{
		RHIGetTextureMemoryStats(Stats);
	}
	return Stats.DedicatedVideoMemory > 0 ? Stats.DedicatedVideoMemory / GraphicsBytesPerMB : 0.0;
}

TSoftObjectPtr<USLQualityPresets> USLGraphicsSettings::FindCatalog()
{
	FString Path;
	GConfig->GetString(TEXT("/Script/SLCore.SLGraphicsSettings"), TEXT("CatalogAsset"), Path, GGameIni);
	return TSoftObjectPtr<USLQualityPresets>(FSoftObjectPath(Path));
}

const USLQualityPresets& USLGraphicsSettings::GetCatalog() const
{
	if (Catalog == nullptr)
	{
		Catalog = FindCatalog().LoadSynchronous();
		if (Catalog == nullptr)
		{
			UE_LOG(LogSLCore, Warning, TEXT("DA_QualityPresets fehlt, es gelten die Einstellungen der Engine. Tools/CreateAssets.ps1 ausfuehren"));
			Catalog = GetDefault<USLQualityPresets>();
		}
	}
	return *Catalog;
}

FName USLGraphicsSettings::GetStep(FName Option) const
{
	const FSLGraphicsOption* const Found = GetCatalog().FindOption(Option);
	if (Found != nullptr && Found->Kind == ESLGraphicsKind::WindowMode)
	{
		for (const FSLGraphicsStep* const Step : GetCatalog().GetSteps(Option))
		{
			if (FMath::RoundToInt32(Step->SettingNumber) == FullscreenMode)
			{
				return Step->Step;
			}
		}
	}
	const FName* const Chosen = Choices.Find(Option);
	return Chosen != nullptr ? *Chosen : NAME_None;
}

bool USLGraphicsSettings::SetStep(FName Option, FName Step)
{
	const FSLGraphicsOption* const Found = GetCatalog().FindOption(Option);
	const FSLGraphicsStep* const NewStep = GetCatalog().FindStep(Option, Step);
	if (Found == nullptr || NewStep == nullptr)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Grafikoption %s hat keine Stufe %s"), *Option.ToString(), *Step.ToString());
		return false;
	}
	Choices.Add(Option, Step);
	if (Found->Kind == ESLGraphicsKind::WindowMode)
	{
		SetFullscreenMode(static_cast<EWindowMode::Type>(FMath::RoundToInt32(NewStep->SettingNumber)));
	}
	return true;
}

ESLGraphicsPreset USLGraphicsSettings::GetPreset() const
{
	return GetCatalog().FindPreset(Choices);
}

void USLGraphicsSettings::SetPreset(ESLGraphicsPreset Preset)
{
	GetCatalog().SetPreset(Preset, Choices);
}

void USLGraphicsSettings::TryChoices(const TMap<FName, FName>& NewChoices)
{
	Choices = NewChoices;
	GetCatalog().Repair(Choices);
	const FGlobalComponentRecreateRenderStateContext Context;
	ApplyNonResolutionSettings();
}

TArray<FIntPoint> USLGraphicsSettings::GetResolutions() const
{
	constexpr int32 MinWidth = 1280;
	constexpr int32 MinHeight = 720;
	const FIntPoint Desktop = GetDesktopResolution();
	TArray<FIntPoint> Sizes;
	if (Desktop.X > 0 && Desktop.Y > 0)
	{
		Sizes.Add(Desktop);
	}
	// Randlos füllt immer den ganzen Schirm. Dort regelt die Hochrechnung die Bildpunkte.
	if (GetFullscreenMode() == EWindowMode::WindowedFullscreen)
	{
		return Sizes;
	}
	// Die Liste der Engine gilt für den ersten Monitor, deshalb zählt nur, was auf den Monitor des Spiels passt.
	FScreenResolutionArray Modes;
	if (GDynamicRHI != nullptr && RHIGetAvailableResolutions(Modes, /*bIgnoreRefreshRate*/ true))
	{
		for (const FScreenResolutionRHI& Mode : Modes)
		{
			const FIntPoint Size(static_cast<int32>(Mode.Width), static_cast<int32>(Mode.Height));
			const bool bFits = Desktop.X <= 0 || (Size.X <= Desktop.X && Size.Y <= Desktop.Y);
			if (bFits && Size.X >= MinWidth && Size.Y >= MinHeight)
			{
				Sizes.AddUnique(Size);
			}
		}
	}
	Sizes.Sort([](const FIntPoint& Left, const FIntPoint& Right) { return Left.X != Right.X ? Left.X > Right.X : Left.Y > Right.Y; });
	return Sizes;
}

double USLGraphicsSettings::GetScreenPixelCount() const
{
	const FIntPoint Size = GetFullscreenMode() == EWindowMode::WindowedFullscreen ? GetDesktopResolution() : GetScreenResolution();
	return Size.X > 0 && Size.Y > 0 ? static_cast<double>(Size.X) * Size.Y : static_cast<double>(GetCatalog().ReferencePixelCount);
}

double USLGraphicsSettings::GetPlannedMemoryMB() const
{
	return GetCatalog().GetMemoryMB(Choices, GetScreenPixelCount());
}

double USLGraphicsSettings::GetPlannedGpuMs() const
{
	return GetCatalog().GetGpuMs(Choices, GetScreenPixelCount());
}

bool USLGraphicsSettings::IsMemoryTight() const
{
	const double CardMB = GetCardMemoryMB();
	return CardMB > 0.0 && GetPlannedMemoryMB() > CardMB * GetCatalog().MaxMemoryPct / 100.0;
}

bool USLGraphicsSettings::HasNewVideoMode() const
{
	return GetScreenResolution() != GetLastConfirmedScreenResolution() || GetFullscreenMode() != GetLastConfirmedFullscreenMode();
}

void USLGraphicsSettings::ApplyChanges()
{
	const bool bNewVideoMode = HasNewVideoMode();
	if (bNewVideoMode)
	{
		// Die Rückfrage läuft schon, bevor das Fenster wechselt. Sonst nähme die Engine die neue Größe sofort als bestätigt.
		const bool bIsRunning = RevertSecondsLeft > 0.0f;
		RevertSecondsLeft = GetCatalog().RevertSec;
		if (!bIsRunning)
		{
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &USLGraphicsSettings::TickRevert));
		}
	}
	{
		// Ohne das baut die Engine ihre Renderdaten nach jeder einzelnen Variable neu auf.
		const FGlobalComponentRecreateRenderStateContext Context;
		ApplyNonResolutionSettings();
		if (bNewVideoMode)
		{
			SendVideoMode();
		}
	}
	SaveSettings();
	RequestUIUpdate();
}

void USLGraphicsSettings::KeepVideoMode()
{
	RevertSecondsLeft = 0.0f;
	ConfirmVideoMode();
	SaveSettings();
}

void USLGraphicsSettings::ConfirmVideoMode()
{
	// Die Engine bestätigt nach jeder neuen Fenstergröße von selbst. Solange die Rückfrage läuft, entscheidet nur der Spieler.
	if (RevertSecondsLeft <= 0.0f)
	{
		Super::ConfirmVideoMode();
	}
}

void USLGraphicsSettings::AdvanceRevert(float DeltaSeconds)
{
	if (RevertSecondsLeft <= 0.0f)
	{
		return;
	}
	RevertSecondsLeft = FMath::Max(0.0f, RevertSecondsLeft - DeltaSeconds);
	if (RevertSecondsLeft <= 0.0f)
	{
		RevertVideoMode();
		SendVideoMode();
		SaveSettings();
		RequestUIUpdate();
		UE_LOG(LogSLCore, Display, TEXT("Niemand hat die neue Aufloesung bestaetigt, es gilt wieder %s"), *GetScreenResolution().ToString());
	}
}

bool USLGraphicsSettings::TickRevert(float DeltaSeconds)
{
	AdvanceRevert(DeltaSeconds);
	return RevertSecondsLeft > 0.0f;
}

void USLGraphicsSettings::SendVideoMode()
{
	ApplyResolutionSettings(/*bCheckForCommandLineOverrides*/ false);
}

bool USLGraphicsSettings::NeedsRestart() const
{
	bool bNeeded = false;
	ForEachVariable([&bNeeded](const FString& Name, const FString& Value, bool bRestart)
	{
		const IConsoleVariable* const Variable = bRestart ? IConsoleManager::Get().FindConsoleVariable(*Name) : nullptr;
		bNeeded |= Variable != nullptr && !FMath::IsNearlyEqual(Variable->GetFloat(), FCString::Atof(*Value));
	});
	return bNeeded;
}

bool USLGraphicsSettings::NeedsBenchmark() const
{
	return !GetCatalog().Options.IsEmpty() && BenchmarkCard != GetCardName();
}

void USLGraphicsSettings::FinishBenchmark(ESLGraphicsPreset Preset)
{
	SetPreset(Preset);
	const double CardMB = GetCardMemoryMB();
	if (CardMB > 0.0)
	{
		const int32 StepCount = GetCatalog().FitMemory(Choices, GetScreenPixelCount(), CardMB * GetCatalog().MaxMemoryPct / 100.0);
		UE_CLOG(StepCount > 0, LogSLCore, Display, TEXT("Die Grafikkarte hat %.0f MB, dafuer %d Optionen eine Stufe niedriger"), CardMB, StepCount);
	}
	BenchmarkCard = GetCardName();
	ApplyChanges();
}

void USLGraphicsSettings::SetToDefaults()
{
	Super::SetToDefaults();
	Choices.Reset();
	BenchmarkCard.Reset();
	GetCatalog().Repair(Choices);
	WriteEngineFields();
}

void USLGraphicsSettings::LoadSettings(bool bForceReload)
{
	Super::LoadSettings(bForceReload);
	const int32 FixCount = GetCatalog().Repair(Choices);
	UE_CLOG(FixCount > 0, LogSLCore, Display, TEXT("%d Grafikoptionen standen nicht oder falsch in den Einstellungen und haben jetzt ihren Standardwert"), FixCount);
	if (FullscreenMode < 0 || FullscreenMode >= EWindowMode::NumWindowModes)
	{
		FullscreenMode = GetDefaultWindowMode();
		LastConfirmedFullscreenMode = FullscreenMode;
	}
	WriteEngineFields();
}

void USLGraphicsSettings::SaveSettings()
{
	// Stürzt das Spiel während der Rückfrage ab, startet es mit dem alten Bild.
	const bool bWaiting = RevertSecondsLeft > 0.0f;
	const TGuardValue<uint32> KeepX(ResolutionSizeX, bWaiting ? LastUserConfirmedResolutionSizeX : ResolutionSizeX);
	const TGuardValue<uint32> KeepY(ResolutionSizeY, bWaiting ? LastUserConfirmedResolutionSizeY : ResolutionSizeY);
	const TGuardValue<int32> KeepMode(FullscreenMode, bWaiting ? LastConfirmedFullscreenMode : FullscreenMode);
	Super::SaveSettings();
}

void USLGraphicsSettings::ApplyNonResolutionSettings()
{
	WriteEngineFields();
	Super::ApplyNonResolutionSettings();
	if (!GIsEditor && GEngine != nullptr && !GEngine->IsInitialized())
	{
		// Beim Start überspringt die Engine diesen Schritt, dann liefe der allererste Start mit ihren eigenen Stufen.
		Scalability::SetQualityLevels(ScalabilityQuality);
	}
	ApplyVariables();
	OnApplied().Broadcast(*this);
}

void USLGraphicsSettings::WriteEngineFields()
{
	const USLQualityPresets& Presets = GetCatalog();
	for (const FSLGraphicsOption& Option : Presets.Options)
	{
		const FSLGraphicsStep* const Step = Presets.FindStep(Option.Id, GetStep(Option.Id));
		if (Step == nullptr)
		{
			continue;
		}
		const bool bIsOn = Step->SettingNumber > 0.0f;
		switch (Option.Kind)
		{
		case ESLGraphicsKind::VSync:
			SetVSyncEnabled(bIsOn);
			break;
		case ESLGraphicsKind::FrameLimit:
			SetFrameRateLimit(Step->SettingNumber);
			break;
		case ESLGraphicsKind::RenderScale:
			ScalabilityQuality.ResolutionQuality = Step->SettingNumber;
			break;
		case ESLGraphicsKind::DynamicResolution:
			SetDynamicResolutionEnabled(bIsOn);
			break;
		case ESLGraphicsKind::Hdr:
			bUseHDRDisplayOutput = bIsOn;
			break;
		default:
			// Anzeigemodus und Auflösung stehen schon in den Feldern der Engine, der Rest sind Variablen.
			break;
		}
	}
	ForEachVariable([this](const FString& Name, const FString& Value, bool)
	{
		if (int32* const Level = FindScalabilityGroup(ScalabilityQuality, Name))
		{
			*Level = FCString::Atoi(*Value);
		}
	});
}

void USLGraphicsSettings::ApplyVariables() const
{
	bool bNewStartValue = false;
	ForEachVariable([&bNewStartValue](const FString& Name, const FString& Value, bool bRestart)
	{
		if (bRestart)
		{
			// Im Editor bleibt die Engine.ini, wie sie ist.
			FString Old;
			const TCHAR* const Section = TEXT("SystemSettings");
			if (!GIsEditor && (!GConfig->GetString(Section, *Name, Old, GEngineIni) || Old != Value))
			{
				GConfig->SetString(Section, *Name, *Value, GEngineIni);
				bNewStartValue = true;
			}
			return;
		}
		Scalability::FQualityLevels Levels;
		if (FindScalabilityGroup(Levels, Name) != nullptr)
		{
			return;
		}
		IConsoleVariable* const Variable = IConsoleManager::Get().FindConsoleVariable(*Name);
		if (Variable == nullptr)
		{
			UE_LOG(LogSLCore, Warning, TEXT("Die Konsolenvariable %s aus DA_QualityPresets gibt es nicht"), *Name);
			return;
		}
		Variable->Set(*Value, ECVF_SetByGameSetting);
	});
	if (bNewStartValue)
	{
		GConfig->Flush(/*bRemoveFromCache*/ false, GEngineIni);
	}
	IConsoleManager::Get().CallAllConsoleVariableSinks();
}

void USLGraphicsSettings::ForEachVariable(TFunctionRef<void(const FString&, const FString&, bool)> Visit) const
{
	const USLQualityPresets& Presets = GetCatalog();
	for (const FSLGraphicsOption& Option : Presets.Options)
	{
		const FSLGraphicsStep* const Step = Presets.FindStep(Option.Id, GetStep(Option.Id));
		if (Step == nullptr)
		{
			continue;
		}
		for (const FString& Variable : Step->Variables)
		{
			FString Name;
			FString Value;
			bool bRestart = false;
			if (FSLGraphicsStep::SplitVariable(Variable, Name, Value, bRestart))
			{
				Visit(Name, Value, bRestart);
			}
		}
	}
}
