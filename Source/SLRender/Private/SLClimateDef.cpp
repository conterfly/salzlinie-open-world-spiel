#include "SLClimateDef.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

float FSLClimateMonth::GetPct(ESLWeather Weather) const
{
	switch (Weather)
	{
	case ESLWeather::Clear: return ClearPct;
	case ESLWeather::Fair: return FairPct;
	case ESLWeather::Cloudy: return CloudyPct;
	case ESLWeather::Overcast: return OvercastPct;
	case ESLWeather::Fog: return FogPct;
	case ESLWeather::Rain: return RainPct;
	case ESLWeather::Thunderstorm: return ThunderstormPct;
	case ESLWeather::Sandstorm: return SandstormPct;
	}
	return 0.0f;
}

const FSLClimateMonth& USLClimateDef::GetMonth(int32 Month) const
{
	static const FSLClimateMonth AlwaysClear = []
	{
		FSLClimateMonth Clear;
		Clear.ClearPct = 100.0f;
		return Clear;
	}();
	return ensureMsgf(Months.IsValidIndex(Month), TEXT("%s hat keinen Monat %d"), *Id.ToString(), Month) ? Months[Month] : AlwaysClear;
}

double USLClimateDef::GetTemperatureC(int32 Month, double Hour) const
{
	constexpr double WarmestHour = 15.0;
	constexpr double HoursPerDay = 24.0;
	const FSLClimateMonth& Values = GetMonth(Month);
	return Values.MeanC + 0.5 * Values.DayRangeC * FMath::Cos(UE_DOUBLE_TWO_PI * (Hour - WarmestHour) / HoursPerDay);
}

#if WITH_EDITOR
EDataValidationResult USLClimateDef::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto Report = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};
	if (Months.Num() != MonthCount)
	{
		Report(FString::Printf(TEXT("Das Klima braucht 12 Monate, es sind %d"), Months.Num()));
	}
	for (int32 Index = 0; Index < Months.Num(); ++Index)
	{
		const FSLClimateMonth& Month = Months[Index];
		float SumPct = 0.0f;
		for (uint8 Weather = 0; Weather <= static_cast<uint8>(ESLWeather::Sandstorm); ++Weather)
		{
			SumPct += Month.GetPct(static_cast<ESLWeather>(Weather));
		}
		constexpr float TolerancePct = 0.05f;
		if (FMath::Abs(SumPct - 100.0f) > TolerancePct)
		{
			Report(FString::Printf(TEXT("Monat %d ergibt %.1f Prozent statt 100"), Index + 1, SumPct));
		}
	}
	return Result;
}
#endif
