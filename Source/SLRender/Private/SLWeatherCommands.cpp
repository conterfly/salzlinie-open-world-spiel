// Konsolenbefehle sl.Weather.Auto, Forecast, Lightning und Region. sl.Weather.Set und Status stehen in SLCore.

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "SLLog.h"
#include "SLWeatherSettings.h"
#include "SLWeatherSubsystem.h"

namespace
{
	USLWeatherSubsystem* FindWeatherSystem(UWorld* World)
	{
		USLWeatherSubsystem* const Weather = World != nullptr ? World->GetSubsystem<USLWeatherSubsystem>() : nullptr;
		if (Weather == nullptr)
		{
			UE_LOG(LogSLRender, Error, TEXT("Das Wetter laeuft nur im Spiel. Zuerst Play druecken"));
		}
		return Weather;
	}

	void LogForecast(const USLWeatherSubsystem& Weather)
	{
		constexpr double SecPerMin = 60.0;
		const UEnum* const Names = StaticEnum<ESLWeather>();
		const auto GetName = [Names](ESLWeather Value) { return Names->GetNameStringByValue(static_cast<int64>(Value)); };
		const FSLWeatherState State = Weather.GetWeather();
		UE_LOG(LogSLRender, Display, TEXT("Jetzt %s%s, naechster Wechsel in %.1f min"), *GetName(State.Target), Weather.IsForced() ? TEXT(" (gewuenscht)") : TEXT(""),
			Weather.GetStayLeftSec() / SecPerMin);
		double StartSec = Weather.GetStayLeftSec();
		int32 Number = 0;
		for (const FSLWeatherStep& Step : Weather.GetForecast())
		{
			UE_LOG(LogSLRender, Display, TEXT("%d. %s in %.1f min, bleibt %.1f min"), ++Number, *GetName(Step.Weather), StartSec / SecPerMin, Step.StaySec / SecPerMin);
			StartSec += Step.StaySec;
		}
	}

	void RunWeatherAuto(UWorld* World)
	{
		if (USLWeatherSubsystem* const Weather = FindWeatherSystem(World))
		{
			constexpr float DebugReturnSec = 10.0f;
			Weather->ReleaseWeather(DebugReturnSec);
			LogForecast(*Weather);
		}
	}

	void RunWeatherForecast(UWorld* World)
	{
		if (const USLWeatherSubsystem* const Weather = FindWeatherSystem(World))
		{
			LogForecast(*Weather);
		}
	}

	void RunWeatherLightning(const TArray<FString>& Args, UWorld* World)
	{
		USLWeatherSubsystem* const Weather = FindWeatherSystem(World);
		if (Weather == nullptr)
		{
			return;
		}
		constexpr double MaxDistanceKm = 20.0;
		const double DistanceKm = Args.Num() == 1 && Args[0].IsNumeric() ? FCString::Atod(*Args[0]) : -1.0;
		if (DistanceKm < 0.0 || DistanceKm > MaxDistanceKm)
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Weather.Lightning 2, Entfernung in km von 0 bis 20"));
			return;
		}
		Weather->StrikeLightning(DistanceKm);
	}

	void RunWeatherRegion(const TArray<FString>& Args, UWorld* World)
	{
		USLWeatherSubsystem* const Weather = FindWeatherSystem(World);
		if (Weather == nullptr)
		{
			return;
		}
		if (Args.Num() != 1)
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Weather.Region Region.PortHalden"));
			return;
		}
		Weather->SetRegion(FName(*Args[0]));
		LogForecast(*Weather);
	}

	const FSLDebugPresets LightningPresets(TEXT("sl.Weather.Lightning"), { TEXT("0.6"), TEXT("2"), TEXT("6") });

	const FAutoConsoleCommandWithWorld WeatherAutoCommand(
		TEXT("sl.Weather.Auto"),
		TEXT("Beendet sl.Weather.Set, das Wetter folgt wieder dem Klima"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunWeatherAuto));

	const FAutoConsoleCommandWithWorld WeatherForecastCommand(
		TEXT("sl.Weather.Forecast"),
		TEXT("Schreibt die naechsten 5 Wetterlagen ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunWeatherForecast));

	const FAutoConsoleCommandWithWorldAndArgs WeatherLightningCommand(
		TEXT("sl.Weather.Lightning"),
		TEXT("Blitz in dieser Entfernung in km, z. B. sl.Weather.Lightning 2. Der Donner folgt nach 2,9 s je km"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunWeatherLightning));

	const FAutoConsoleCommandWithWorldAndArgs WeatherRegionCommand(
		TEXT("sl.Weather.Region"),
		TEXT("Wechselt das Klima, z. B. sl.Weather.Region Region.PortHalden"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunWeatherRegion));
}

#endif
