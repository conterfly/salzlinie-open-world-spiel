#include "SLWeatherSequence.h"

#include "Math/RandomStream.h"
#include "SLClimateDef.h"
#include "SLSkyDef.h"
#include "SLWeatherDef.h"
#include "SLWeatherSettings.h"

namespace
{
	/** Fällt der Unterschied um 0,25 kleiner aus, folgt das Wetter rund dreimal so oft. */
	constexpr double SimilarityStrength = 4.5;

	/** Sicht von 40 m bis 20 km sind rund sechs natürliche Logarithmen. */
	constexpr double SightLogRange = 6.2;
	constexpr double FullRain = 25.0;

	/** Fehlt einem Wetter so viel Zeit, kommt es rund 2,7-mal so oft. Entspricht fünf Wetterlagen. */
	constexpr double BalanceSec = 4500.0;
	constexpr double MaxBalance = 1.5;

	/** So häufiges Wetter darf beliebig lange bleiben, zum Beispiel klarer Himmel in der Wüste. */
	constexpr float CommonPct = 30.0f;
}

void FSLWeatherSequence::SetUp(const USLWeatherSettings& InSettings)
{
	Settings = &InSettings;
	double LargestSum = 0.0;
	for (int32 From = 0; From < Count; ++From)
	{
		double Sum = 0.0;
		for (int32 To = 0; To < Count; ++To)
		{
			const double Similarity = FMath::Exp(-SimilarityStrength * GetDistance01(static_cast<ESLWeather>(From), static_cast<ESLWeather>(To)));
			Steps[From][To] = From == To ? 0.0 : FMath::Lerp(Similarity, 1.0, static_cast<double>(Settings->SurpriseShare01));
			Sum += Steps[From][To];
		}
		LargestSum = FMath::Max(LargestSum, Sum);
	}
	for (FRow& Row : Steps)
	{
		for (double& Weight : Row)
		{
			Weight /= FMath::Max(LargestSum, UE_DOUBLE_SMALL_NUMBER);
		}
	}
}

double FSLWeatherSequence::GetDistance01(ESLWeather A, ESLWeather B) const
{
	const USLWeatherDef* const First = Settings != nullptr ? Settings->FindWeather(A) : nullptr;
	const USLWeatherDef* const Second = Settings != nullptr ? Settings->FindWeather(B) : nullptr;
	if (First == nullptr || Second == nullptr || First->Sky == nullptr || Second->Sky == nullptr)
	{
		return A == B ? 0.0 : 1.0;
	}
	const double Cover = FMath::Abs(First->Sky->State.Coverage01 - Second->Sky->State.Coverage01);
	const double Sight = FMath::Abs(FMath::Loge(static_cast<double>(First->Values.SightM) / Second->Values.SightM)) / SightLogRange;
	const double Rain = FMath::Abs(First->Values.RainMmH - Second->Values.RainMmH) / FullRain;
	const double Dust = FMath::Abs(First->Values.Dust01 - Second->Values.Dust01);
	return FMath::Min(1.0, 0.45 * Cover + 0.35 * Sight + 0.45 * Rain + 0.3 * Dust);
}

double FSLWeatherSequence::GetBlendSec(ESLWeather From, ESLWeather To) const
{
	return Settings != nullptr ? FMath::Lerp(static_cast<double>(Settings->MinBlendSec), static_cast<double>(Settings->MaxBlendSec), GetDistance01(From, To)) : 0.0;
}

FSLWeatherSequence::FRow FSLWeatherSequence::GetRow(const USLClimateDef& Climate, int32 Month, ESLWeather From) const
{
	// Jedes Wetter bleibt im Mittel gleich lang. Deshalb ist der Anteil an der Zeit auch der Anteil an den Wechseln.
	const FSLClimateMonth& Shares = Climate.GetMonth(Month);
	const auto GetWanted = [this, &Shares](int32 Index)
	{
		return Shares.GetPct(static_cast<ESLWeather>(Index)) * FMath::Exp(FMath::Clamp(Balance[Index] / BalanceSec, -MaxBalance, MaxBalance));
	};
	const int32 FromIndex = static_cast<int32>(From);
	const double FromPct = GetWanted(FromIndex);
	FRow Row;
	double Sum = 0.0;
	for (int32 To = 0; To < Count; ++To)
	{
		const double ToPct = GetWanted(To);
		const double Accepted = FromPct > 0.0 ? FMath::Min(1.0, ToPct / FromPct) : (ToPct > 0.0 ? 1.0 : 0.0);
		Row[To] = To == FromIndex ? 0.0 : Steps[FromIndex][To] * Accepted;
		Sum += Row[To];
	}
	if (FromPct > 0.0)
	{
		Row[FromIndex] = FMath::Max(0.0, 1.0 - Sum);
	}
	else if (Sum > 0.0)
	{
		// Dieses Wetter gibt es hier nicht, zum Beispiel nach einem Wechsel der Region. Dann geht es auf jeden Fall weiter.
		for (double& Chance : Row)
		{
			Chance /= Sum;
		}
	}
	return Row;
}

FSLWeatherStep FSLWeatherSequence::Draw(const USLClimateDef& Climate, int32 Month, ESLWeather From, FRandomStream& Random)
{
	constexpr double SecPerMin = 60.0;
	FSLWeatherStep Step;
	Step.Weather = From;
	if (Settings == nullptr)
	{
		return Step;
	}
	FRow Row = GetRow(Climate, Month, From);
	double Others = 0.0;
	for (int32 To = 0; To < Count; ++To)
	{
		Others += To != static_cast<int32>(From) ? Row[To] : 0.0;
	}
	const FSLClimateMonth& Shares = Climate.GetMonth(Month);
	const bool bCommon = Shares.GetPct(From) >= CommonPct;
	if (RepeatCount >= Settings->MaxRepeatCount && Others > 0.0 && !bCommon)
	{
		// Eine Stunde Nebel am Stück will niemand. Was an Zeit fehlt, holt die Bilanz später nach.
		Row[static_cast<int32>(From)] = 0.0;
		for (double& Chance : Row)
		{
			Chance /= Others;
		}
	}
	double Rest = Random.GetFraction();
	for (int32 To = 0; To < Count; ++To)
	{
		if (Row[To] > 0.0)
		{
			// Rundet die Summe knapp unter 1, gilt das letzte mögliche Wetter.
			Step.Weather = static_cast<ESLWeather>(To);
			Rest -= Row[To];
			if (Rest < 0.0)
			{
				break;
			}
		}
	}
	RepeatCount = Step.Weather == From ? RepeatCount + 1 : 0;
	Step.StaySec = SecPerMin * FMath::Lerp(static_cast<double>(Settings->MinStayMin), static_cast<double>(Settings->MaxStayMin), static_cast<double>(Random.GetFraction()));

	constexpr double FullPct = 100.0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Balance[Index] += Step.StaySec * Shares.GetPct(static_cast<ESLWeather>(Index)) / FullPct;
	}
	Balance[static_cast<int32>(Step.Weather)] -= Step.StaySec;
	return Step;
}

void FSLWeatherSequence::Serialize(FArchive& Ar)
{
	for (double& Seconds : Balance)
	{
		Ar << Seconds;
		Seconds = FMath::IsFinite(Seconds) ? Seconds : 0.0;
	}
	Ar << RepeatCount;
	RepeatCount = FMath::Max(0, RepeatCount);
}
