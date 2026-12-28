#include "SLPlantSap.h"

namespace
{
	/** Dünner Saft ist nach dieser Zeit zu zwei Dritteln draußen. */
	constexpr double ThinFlowSec = 40.0;

	/** Auf so viel Schnitt bezieht sich FSLPlantSap::CutMl. */
	constexpr double UnitCutCm = 10.0;

	constexpr double HoursPerDay = 24.0;
	constexpr double MlPerL = 1000.0;
}

bool FSLPlantWound::IsTapSeason(const FSLPlantSap& Sap, int32 MonthNumber)
{
	const bool bAfterStart = MonthNumber >= Sap.TapFirstMonthNumber;
	const bool bBeforeEnd = MonthNumber <= Sap.TapLastMonthNumber;
	return Sap.TapPerDayL > 0.0f && (Sap.TapFirstMonthNumber <= Sap.TapLastMonthNumber ? bAfterStart && bBeforeEnd : bAfterStart || bBeforeEnd);
}

double FSLPlantWound::GetCutMl(const FSLPlantSap& Sap, double LengthCm, double AgeSec)
{
	if (Sap.Kind == ESLSapKind::None || LengthCm <= 0.0 || AgeSec <= 0.0)
	{
		return 0.0;
	}
	const double FlowSec = ThinFlowSec * FMath::Sqrt(FMath::Max<double>(Sap.ViscosityFactor, 1.0));
	return Sap.CutMl * LengthCm / UnitCutCm * (1.0 - FMath::Exp(-AgeSec / FlowSec));
}

double FSLPlantWound::GetTapMlPerHour(const FSLPlantSap& Sap, int32 MonthNumber, double AgeDays)
{
	if (AgeDays < 0.0 || !IsTapSeason(Sap, MonthNumber))
	{
		return 0.0;
	}
	// Der Baum verschließt das Loch langsam von innen.
	const double Open01 = FMath::Clamp(1.0 - AgeDays / TapLifeDays, 0.0, 1.0);
	return Sap.TapPerDayL * MlPerL / HoursPerDay * FMath::Sqrt(Open01);
}

double FSLPlantWound::GetHealed01(double AgeDays)
{
	return FMath::Clamp(AgeDays / HealDays, 0.0, 1.0);
}
