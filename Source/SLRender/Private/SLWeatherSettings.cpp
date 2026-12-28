#include "SLWeatherSettings.h"

#include "SLClimateDef.h"
#include "SLWeatherDef.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const USLWeatherDef* USLWeatherSettings::FindWeather(ESLWeather Weather) const
{
	const int32 Index = static_cast<int32>(Weather);
	return Weathers.IsValidIndex(Index) ? Weathers[Index].Get() : nullptr;
}

const USLClimateDef* USLWeatherSettings::FindClimate(FName RegionId) const
{
	for (const USLClimateDef* const Climate : Climates)
	{
		if (Climate != nullptr && Climate->RegionIds.Contains(RegionId))
		{
			return Climate;
		}
	}
	return Climates.IsEmpty() ? nullptr : Climates[0].Get();
}

#if WITH_EDITOR
EDataValidationResult USLWeatherSettings::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto Check = [&Context, &Result](bool bOk, const TCHAR* Problem)
	{
		if (!bOk)
		{
			Context.AddError(FText::FromString(Problem));
			Result = EDataValidationResult::Invalid;
		}
	};
	constexpr float SecPerMin = 60.0f;
	constexpr float MinHoldMin = 6.0f;
	Check(Weathers.Num() == WeatherCount, TEXT("Weathers braucht genau 8 Eintraege in der Reihenfolge von ESLWeather"));
	Check(MinStayMin <= MaxStayMin, TEXT("MinStayMin muss kleiner als MaxStayMin sein"));
	Check(MinBlendSec <= MaxBlendSec, TEXT("MinBlendSec muss kleiner als MaxBlendSec sein"));
	Check(MinStayMin - MaxBlendSec / SecPerMin >= MinHoldMin, TEXT("Nach dem laengsten Uebergang muessen vom kuerzesten Wetter 6 min uebrig bleiben"));
	Check(MinStrikeSec <= MaxStrikeSec && MinStrikeKm <= MaxStrikeKm, TEXT("Bei den Blitzen ist ein Mindestwert groesser als der Hoechstwert"));
	return Result;
}
#endif
