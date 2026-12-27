#include "SLVehiclePhys.h"

#include "SLTireCurve.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const USLTireCurve& USLVehiclePhys::GetTireCurve() const
{
	return TireCurve != nullptr ? *TireCurve : *GetDefault<USLTireCurve>();
}

#if WITH_EDITOR
EDataValidationResult USLVehiclePhys::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto Require = [&Context, &Result](bool bValid, const TCHAR* Problem)
	{
		if (!bValid)
		{
			Context.AddError(FText::FromString(Problem));
			Result = EDataValidationResult::Invalid;
		}
	};
	Require(IdleRpm < PeakTorqueRpm && PeakTorqueRpm < LimitRpm, TEXT("Drehzahlen: IdleRpm < PeakTorqueRpm < LimitRpm ist noetig"));
	Require(IdleRpm < LaunchRpm && LaunchRpm < UpshiftRpm, TEXT("LaunchRpm muss zwischen IdleRpm und UpshiftRpm liegen"));
	Require(EcoUpshiftRpm <= UpshiftRpm && UpshiftRpm <= LimitRpm, TEXT("Schalten: EcoUpshiftRpm <= UpshiftRpm <= LimitRpm ist noetig"));
	Require(FastSteerDeg <= MaxSteerDeg, TEXT("FastSteerDeg darf nicht groesser sein als MaxSteerDeg"));
	Require(FMath::Max(FrontTrackM, RearTrackM) <= WidthM, TEXT("Die Spurweite ist groesser als WidthM"));
	Require(WheelbaseM < LengthM, TEXT("WheelbaseM muss kleiner sein als LengthM"));
	Require(ClearanceM < MassHeightM && MassHeightM < HeightM, TEXT("Der Schwerpunkt muss zwischen ClearanceM und HeightM liegen"));
	for (int32 Index = 1; Index < GearFactor.Num(); ++Index)
	{
		Require(GearFactor[Index] < GearFactor[Index - 1], TEXT("GearFactor muss von Gang zu Gang kleiner werden"));
	}
	return Result;
}
#endif
