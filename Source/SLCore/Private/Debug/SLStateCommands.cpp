// Konsolenbefehle für Spielzustände, die andere Module liefern: Wetter (023), Fahndung (063) und Konto (077).
// Fehlt das Modul noch, sagt der Befehl das, statt still nichts zu tun.

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/SLWallet.h"
#include "Interfaces/SLWanted.h"
#include "Interfaces/SLWeather.h"
#include "Interfaces/SLWorldClock.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLServices.h"

namespace
{
	constexpr int32 MaxWantedLevel = 5;

	/** Druck, der jede Fahndungsstufe sicher auf 0 bringt oder erreicht. */
	constexpr int32 MaxHeat = 1000;

	/** Kurz, damit man das neue Wetter sofort sieht. */
	constexpr float DebugWeatherSec = 2.0f;

	/** nullptr mit Hinweis im Log, solange das Modul fehlt. */
	template <typename InterfaceType>
	InterfaceType* FindProvider(const UWorld* World, const TCHAR* Module)
	{
		const USLServices* const Services = USLServices::Get(World);
		if (Services == nullptr)
		{
			UE_LOG(LogSLCore, Error, TEXT("Kein laufendes Spiel. Zuerst Play druecken"));
			return nullptr;
		}
		if (!Services->HasProvider<InterfaceType>())
		{
			UE_LOG(LogSLCore, Error, TEXT("Wirkt erst mit Modul %s"), Module);
			return nullptr;
		}
		return Services->Find<InterfaceType>();
	}

	FString GetWeatherName(ESLWeather Weather)
	{
		return StaticEnum<ESLWeather>()->GetNameStringByValue(static_cast<int64>(Weather));
	}

	void PrintWeather(UWorld* World)
	{
		if (const ISLWeather* const Service = FindProvider<ISLWeather>(World, TEXT("023 Wetter")))
		{
			const FSLWeatherState State = Service->GetWeather();
			UE_LOG(LogSLCore, Display, TEXT("Wetter %s, Ziel %s zu %.0f %% | Regen %.1f mm/h | Wind %.1f m/s | %.0f Grad"), *GetWeatherName(State.Current),
				*GetWeatherName(State.Target), State.Alpha * 100.0f, State.RainMmH, State.WindMs.Size(), State.TemperatureC);
		}
	}

	void SetWeather(const TArray<FString>& Args, UWorld* World)
	{
		ISLWeather* const Service = FindProvider<ISLWeather>(World, TEXT("023 Wetter"));
		if (Service == nullptr)
		{
			return;
		}
		const int64 Value = Args.IsEmpty() ? INDEX_NONE : StaticEnum<ESLWeather>()->GetValueByNameString(Args[0]);
		if (Value == INDEX_NONE)
		{
			UE_LOG(LogSLCore, Error, TEXT("Wetter angeben: Clear, Fair, Cloudy, Overcast, Fog, Rain, Thunderstorm oder Sandstorm"));
			return;
		}
		const float TransitionSec = Args.Num() > 1 ? FMath::Max(0.0f, FCString::Atof(*Args[1])) : DebugWeatherSec;
		Service->RequestWeather(static_cast<ESLWeather>(Value), TransitionSec);
		UE_LOG(LogSLCore, Display, TEXT("Wetter %s in %.0f s"), *GetWeatherName(static_cast<ESLWeather>(Value)), TransitionSec);
	}

	void PrintWanted(UWorld* World)
	{
		if (const ISLWanted* const Service = FindProvider<ISLWanted>(World, TEXT("063 Fahndung")))
		{
			UE_LOG(LogSLCore, Display, TEXT("Fahndungsstufe %d"), Service->GetLevel());
		}
	}

	void SetWanted(const TArray<FString>& Args, UWorld* World)
	{
		ISLWanted* const Service = FindProvider<ISLWanted>(World, TEXT("063 Fahndung"));
		if (Service == nullptr)
		{
			return;
		}
		const int32 Level = Args.Num() == 1 && Args[0].IsNumeric() ? FCString::Atoi(*Args[0]) : INDEX_NONE;
		if (Level < 0 || Level > MaxWantedLevel)
		{
			UE_LOG(LogSLCore, Error, TEXT("Fahndungsstufe von 0 bis %d angeben"), MaxWantedLevel);
			return;
		}
		// Die Schwellen der Stufen kennt nur Modul 063, deshalb in kleinen Schritten bis zur gewünschten Stufe.
		Service->AddHeat(-static_cast<float>(MaxHeat), SLTags::Debug);
		for (int32 Count = 0; Count < MaxHeat && Service->GetLevel() < Level; ++Count)
		{
			Service->AddHeat(1.0f, SLTags::Debug);
		}
		UE_LOG(LogSLCore, Display, TEXT("Fahndungsstufe %d"), Service->GetLevel());
	}

	void PrintMoney(UWorld* World)
	{
		if (const ISLWallet* const Service = FindProvider<ISLWallet>(World, TEXT("077 Geld")))
		{
			UE_LOG(LogSLCore, Display, TEXT("Kontostand %.2f Credits"), Service->GetBalanceCents() / 100.0);
		}
	}

	/** Bucht einen Betrag oder stellt den Kontostand darauf ein. */
	void ChangeMoney(const TArray<FString>& Args, const UWorld* World, bool bAbsolute)
	{
		ISLWallet* const Service = FindProvider<ISLWallet>(World, TEXT("077 Geld"));
		if (Service == nullptr)
		{
			return;
		}
		if (Args.Num() != 1 || !Args[0].IsNumeric())
		{
			UE_LOG(LogSLCore, Error, TEXT("Betrag in Credits angeben, mit Punkt statt Komma"));
			return;
		}
		const int64 Cents = FMath::RoundToInt64(FCString::Atod(*Args[0]) * 100.0);
		Service->AddCents(bAbsolute ? Cents - Service->GetBalanceCents() : Cents, SLTags::Debug);
		UE_LOG(LogSLCore, Display, TEXT("Kontostand %.2f Credits"), Service->GetBalanceCents() / 100.0);
	}

	void SetMoney(const TArray<FString>& Args, UWorld* World)
	{
		ChangeMoney(Args, World, /*bAbsolute*/ true);
	}

	void AddMoney(const TArray<FString>& Args, UWorld* World)
	{
		ChangeMoney(Args, World, /*bAbsolute*/ false);
	}

	void PrintTime(UWorld* World)
	{
		if (const ISLWorldClock* const Service = FindProvider<ISLWorldClock>(World, TEXT("002 Architektur")))
		{
			UE_LOG(LogSLCore, Display, TEXT("Spieltag %d, %.2f Uhr"), Service->GetGameDay(), Service->GetGameHour());
		}
	}

	const FSLDebugPresets WeatherPresets(TEXT("sl.Weather.Set"), {
		TEXT("Clear"), TEXT("Fair"), TEXT("Cloudy"), TEXT("Overcast"), TEXT("Fog"), TEXT("Rain"), TEXT("Thunderstorm"), TEXT("Sandstorm")
	});
	const FSLDebugPresets WantedPresets(TEXT("sl.Wanted.Set"), { TEXT("0"), TEXT("1"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5") });
	const FSLDebugPresets SetMoneyPresets(TEXT("sl.Money.Set"), { TEXT("0"), TEXT("1000"), TEXT("100000") });
	const FSLDebugPresets AddMoneyPresets(TEXT("sl.Money.Add"), { TEXT("100"), TEXT("10000"), TEXT("-100") });

	const FAutoConsoleCommandWithWorld PrintTimeCommand(
		TEXT("sl.Time.Status"),
		TEXT("Schreibt Spieltag und Uhrzeit ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&PrintTime));

	const FAutoConsoleCommandWithWorldAndArgs SetWeatherCommand(
		TEXT("sl.Weather.Set"),
		TEXT("Wechselt das Wetter, z. B. sl.Weather.Set Rain. Zweite Angabe: Dauer des Wechsels in Sekunden"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetWeather));

	const FAutoConsoleCommandWithWorld PrintWeatherCommand(
		TEXT("sl.Weather.Status"),
		TEXT("Schreibt das Wetter ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&PrintWeather));

	const FAutoConsoleCommandWithWorldAndArgs SetWantedCommand(
		TEXT("sl.Wanted.Set"),
		TEXT("Setzt die Fahndungsstufe von 0 bis 5"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetWanted));

	const FAutoConsoleCommandWithWorld PrintWantedCommand(
		TEXT("sl.Wanted.Status"),
		TEXT("Schreibt die Fahndungsstufe ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&PrintWanted));

	const FAutoConsoleCommandWithWorldAndArgs SetMoneyCommand(
		TEXT("sl.Money.Set"),
		TEXT("Setzt den Kontostand in Credits"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetMoney));

	const FAutoConsoleCommandWithWorldAndArgs AddMoneyCommand(
		TEXT("sl.Money.Add"),
		TEXT("Bucht einen Betrag in Credits, auch negativ"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&AddMoney));

	const FAutoConsoleCommandWithWorld PrintMoneyCommand(
		TEXT("sl.Money.Status"),
		TEXT("Schreibt den Kontostand ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&PrintMoney));
}

#endif
