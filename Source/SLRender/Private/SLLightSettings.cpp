#include "SLLightSettings.h"

#include "Algo/BinarySearch.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace
{
	/** Zwischen zwei positiven Werten im Verhältnis: In der Dämmerung ändert sich die Helligkeit je Grad um einen festen Faktor. */
	float Blend(float From, float To, double Share01)
	{
		if (From > 0.0f && To > 0.0f)
		{
			return static_cast<float>(From * FMath::Pow(static_cast<double>(To) / From, Share01));
		}
		return static_cast<float>(FMath::Lerp(static_cast<double>(From), static_cast<double>(To), Share01));
	}
}

FSLLightCurvePoint USLLightSettings::SampleCurve(double HeightDeg) const
{
	if (Curve.IsEmpty())
	{
		// Notlicht, solange das Asset fehlt: heller Tag, dunkle Nacht.
		FSLLightCurvePoint Fallback;
		Fallback.HeightDeg = static_cast<float>(HeightDeg);
		if (HeightDeg > 0.0)
		{
			Fallback.SunLx = 130000.0f;
			Fallback.MoonLx = 0.26f;
			Fallback.SkyShare01 = 0.07f;
		}
		else
		{
			Fallback.NightLx = 0.002f;
		}
		return Fallback;
	}

	const int32 Upper = Algo::LowerBoundBy(Curve, HeightDeg, [](const FSLLightCurvePoint& Point) { return static_cast<double>(Point.HeightDeg); });
	if (Upper == 0)
	{
		return Curve[0];
	}
	if (Upper == Curve.Num())
	{
		return Curve.Last();
	}

	const FSLLightCurvePoint& From = Curve[Upper - 1];
	const FSLLightCurvePoint& To = Curve[Upper];
	const double Share01 = (HeightDeg - From.HeightDeg) / (static_cast<double>(To.HeightDeg) - From.HeightDeg);
	FSLLightCurvePoint Result;
	Result.HeightDeg = static_cast<float>(HeightDeg);
	Result.SunLx = Blend(From.SunLx, To.SunLx, Share01);
	Result.MoonLx = Blend(From.MoonLx, To.MoonLx, Share01);
	Result.NightLx = Blend(From.NightLx, To.NightLx, Share01);
	Result.SkyShare01 = Blend(From.SkyShare01, To.SkyShare01, Share01);
	return Result;
}

#if WITH_EDITOR
EDataValidationResult USLLightSettings::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	for (int32 Index = 1; Index < Curve.Num(); ++Index)
	{
		if (Curve[Index].HeightDeg <= Curve[Index - 1].HeightDeg)
		{
			Context.AddError(FText::FromString(FString::Printf(TEXT("Curve[%d]: HeightDeg muss von Zeile zu Zeile steigen"), Index)));
			Result = EDataValidationResult::Invalid;
		}
	}
	if (MinEv100 >= MaxEv100)
	{
		Context.AddError(FText::FromString(TEXT("MinEv100 muss kleiner als MaxEv100 sein")));
		Result = EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
