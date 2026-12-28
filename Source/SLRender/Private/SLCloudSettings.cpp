#include "SLCloudSettings.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"

EDataValidationResult USLCloudSettings::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto Report = [&Context, &Result](const TCHAR* Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};
	if (WeatherPixels.Num() != WeatherSize * WeatherSize || NoiseVoxels.Num() != NoiseSize * NoiseSize * NoiseSize)
	{
		Report(TEXT("Wetterkarte oder Wolkenrauschen fehlt. DA_CloudSettings loeschen und Tools/CreateAssets.ps1 neu starten"));
	}
	if (Low.BottomM >= Middle.BottomM || Middle.BottomM + MiddleThicknessM >= High.BottomM)
	{
		Report(TEXT("Die drei Schichten muessen von unten nach oben liegen und duerfen sich nicht ueberlappen"));
	}
	if (MinSpeedKmh > MaxSpeedKmh)
	{
		Report(TEXT("MinSpeedKmh muss kleiner als MaxSpeedKmh sein"));
	}
	return Result;
}
#endif
