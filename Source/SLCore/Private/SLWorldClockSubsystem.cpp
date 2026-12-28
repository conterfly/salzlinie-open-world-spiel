#include "SLWorldClockSubsystem.h"

#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "Save/SLSaveSubsystem.h"
#include "SLClockSettings.h"
#include "SLCoreCsv.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLServices.h"
#include "Stats/Stats.h"

namespace
{
	constexpr double HoursPerDay = 24.0;
}

void USLWorldClockSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const USLClockSettings* Settings = nullptr;
	if (!SettingsAsset.IsNull() && FPackageName::DoesPackageExist(SettingsAsset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: winziges Asset, wird vor dem ersten Frame gebraucht.
		Settings = SettingsAsset.LoadSynchronous();
	}
	if (Settings == nullptr)
	{
		UE_LOG(LogSLCore, Warning, TEXT("DA_ClockSettings fehlt (%s), es gelten die Standardwerte"), *SettingsAsset.ToString());
		Settings = GetDefault<USLClockSettings>();
	}
	ApplySettings(*Settings);

	RegisterService();
}

void USLWorldClockSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Je nach Startweg (z. B. PIE) kennt die Welt ihre Spielinstanz in Initialize noch nicht.
	RegisterService();
}

void USLWorldClockSubsystem::Deinitialize()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Unregister<ISLWorldClock>(this);
	}
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->UnregisterSaveable(*this);
	}
	Super::Deinitialize();
}

bool USLWorldClockSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USLWorldClockSubsystem::RegisterService()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Register<ISLWorldClock>(this);
	}
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->RegisterSaveable(*this);
	}
}

void USLWorldClockSubsystem::ApplySettings(const USLClockSettings& Settings)
{
	TotalGameHours = Settings.StartHour;
	RealSecondsPerDay = FMath::Max(1.0, static_cast<double>(Settings.MinutesPerDay) * 60.0);
}

void USLWorldClockSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SL_TIMING_SCOPE(SLCore, WorldClock, Gameplay);

	// Erst malnehmen, dann teilen: So entsteht je Frame nur ein einziger Rundungsfehler.
	AdvanceHours(static_cast<double>(DeltaTime) * CurrentTimeScale * HoursPerDay / RealSecondsPerDay);
}

void USLWorldClockSubsystem::AdvanceHours(double Hours)
{
	if (!ensureMsgf(FMath::IsFinite(Hours) && Hours >= 0.0, TEXT("Die Uhr laeuft nur vorwaerts, nicht um %f Stunden"), Hours))
	{
		return;
	}
	const int64 OldHour = FMath::FloorToInt64(TotalGameHours);
	TotalGameHours += Hours;

	const int64 NewHour = FMath::FloorToInt64(TotalGameHours);
	if (NewHour == OldHour)
	{
		return;
	}

	// Bei hohem Zeitfaktor oder einem Ruckler können mehrere Stunden in einen Frame fallen. Keine auslassen.
	for (int64 Hour = OldHour + 1; Hour <= NewHour; ++Hour)
	{
		SendHour(Hour);
	}
}

void USLWorldClockSubsystem::SendHour(int64 TotalHour) const
{
	if (USLEventBus* const EventBus = USLEventBus::Get(this))
	{
		FSLHourPayload Payload;
		Payload.Hour = static_cast<int32>(TotalHour % 24);
		EventBus->BroadcastStruct(SLTags::Event_Time_HourChanged, Payload);
	}
}

void USLWorldClockSubsystem::WriteSave(FArchive& Ar)
{
	Ar << TotalGameHours;
}

void USLWorldClockSubsystem::ReadSave(FArchive& Ar, int32 Version)
{
	double SavedHours = 0.0;
	Ar << SavedHours;
	if (ensureMsgf(!Ar.IsError() && FMath::IsFinite(SavedHours) && SavedHours >= 0.0, TEXT("Ungueltige Uhrzeit im Spielstand: %f"), SavedHours))
	{
		TotalGameHours = SavedHours;
		SendHour(FMath::FloorToInt64(TotalGameHours));
	}
}

void USLWorldClockSubsystem::AdvanceToHour(double Hour)
{
	AdvanceHours(FMath::Fmod(Hour - FMath::Fmod(TotalGameHours, HoursPerDay) + HoursPerDay, HoursPerDay));
}

TStatId USLWorldClockSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLWorldClockSubsystem, STATGROUP_Tickables);
}

float USLWorldClockSubsystem::GetGameHour() const
{
	// Kurz vor Mitternacht kann die Umwandlung in float auf 24 aufrunden.
	const float Hour = static_cast<float>(FMath::Fmod(TotalGameHours, HoursPerDay));
	return Hour < 24.0f ? Hour : 0.0f;
}

int32 USLWorldClockSubsystem::GetGameDay() const
{
	return static_cast<int32>(FMath::FloorToInt64(TotalGameHours / HoursPerDay));
}

void USLWorldClockSubsystem::SetTimeScale(float TimeScale)
{
	const float Clamped = FMath::IsFinite(TimeScale) ? FMath::Clamp(TimeScale, 0.0f, MaxTimeScale) : 1.0f;
	ensureMsgf(Clamped == TimeScale, TEXT("Zeitfaktor %f liegt nicht zwischen 0 und %f"), TimeScale, MaxTimeScale);
	CurrentTimeScale = Clamped;
}
