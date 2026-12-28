#include "SLSunMath.h"

namespace
{
	/** Ort am Himmel, unabhängig vom Standort des Betrachters. */
	struct FSkyPosition
	{
		double DeclinationRad = 0.0;
		double AscensionRad = 0.0;
	};

	double GetYearDays(int32 YearDay, double SolarHour)
	{
		return YearDay - 1 + SolarHour / 24.0;
	}

	/** Mittlere Länge der Sonne, wächst gleichmäßig. Zugleich die Rektaszension, die um 12 Uhr im Süden steht. */
	double GetMeanLongitudeDeg(double Days)
	{
		return 280.4 + 0.9856474 * Days;
	}

	/** Länge der Sonne auf ihrer Jahresbahn, Kurzformel des Astronomical Almanac. Die Jahreslänge steckt in den Faktoren. */
	double GetSunLongitudeDeg(int32 YearDay, double SolarHour)
	{
		const double Days = GetYearDays(YearDay, SolarHour);
		const double MeanAnomalyRad = FMath::DegreesToRadians(357.2 + 0.9856003 * Days);
		return GetMeanLongitudeDeg(Days) + 1.915 * FMath::Sin(MeanAnomalyRad) + 0.020 * FMath::Sin(2.0 * MeanAnomalyRad);
	}

	FSkyPosition ToSkyPosition(double LongitudeDeg)
	{
		// Neigung der Erdachse
		constexpr double TiltDeg = 23.44;
		const double LongitudeRad = FMath::DegreesToRadians(LongitudeDeg);
		const double TiltRad = FMath::DegreesToRadians(TiltDeg);
		return { FMath::Asin(FMath::Sin(TiltRad) * FMath::Sin(LongitudeRad)), FMath::Atan2(FMath::Cos(TiltRad) * FMath::Sin(LongitudeRad), FMath::Cos(LongitudeRad)) };
	}

	/** HourAngleRad ist 0 im höchsten Punkt und wächst nach Westen. */
	FVector ToWorld(double LatitudeDeg, double DeclinationRad, double HourAngleRad)
	{
		const double LatitudeRad = FMath::DegreesToRadians(LatitudeDeg);
		const double Along = FMath::Cos(DeclinationRad) * FMath::Cos(HourAngleRad);
		const double Up = FMath::Sin(DeclinationRad);
		return FVector(
			-FMath::Cos(DeclinationRad) * FMath::Sin(HourAngleRad),
			Along * FMath::Sin(LatitudeRad) - Up * FMath::Cos(LatitudeRad),
			Along * FMath::Cos(LatitudeRad) + Up * FMath::Sin(LatitudeRad));
	}

	double GetSunHourAngleRad(double SolarHour)
	{
		return FMath::DegreesToRadians((SolarHour - 12.0) * USLSunMath::DegreesPerHour);
	}
}

FVector USLSunMath::GetSunDirection(double LatitudeDeg, int32 YearDay, double SolarHour)
{
	const FSkyPosition Sun = ToSkyPosition(GetSunLongitudeDeg(YearDay, SolarHour));
	return ToWorld(LatitudeDeg, Sun.DeclinationRad, GetSunHourAngleRad(SolarHour));
}

FVector USLSunMath::GetMoonDirection(double LatitudeDeg, int32 YearDay, double SolarHour, double MoonAge01)
{
	const double SunLongitudeDeg = GetSunLongitudeDeg(YearDay, SolarHour);
	const FSkyPosition Sun = ToSkyPosition(SunLongitudeDeg);
	const FSkyPosition Moon = ToSkyPosition(SunLongitudeDeg + MoonAge01 * 360.0);
	// Der Mond folgt der Sonne mit dem Abstand ihrer Rektaszensionen.
	return ToWorld(LatitudeDeg, Moon.DeclinationRad, GetSunHourAngleRad(SolarHour) + Sun.AscensionRad - Moon.AscensionRad);
}

double USLSunMath::GetMoonAge01(double TotalDays, double StartAgeDays, double PeriodDays)
{
	if (!ensureMsgf(PeriodDays > 0.0, TEXT("Die Mondphase braucht eine Dauer ueber 0 Tagen")))
	{
		return 0.0;
	}
	return FMath::Frac((TotalDays + StartAgeDays) / PeriodDays);
}

double USLSunMath::GetMoonLightShare01(double MoonAge01)
{
	// Krisciunas und Schaefer 1991: Helligkeit in Größenklassen über dem Winkel zum Vollmond
	const double AngleDeg = FMath::Abs(MoonAge01 - 0.5) * 360.0;
	const double Magnitude = 0.026 * AngleDeg + 4.0e-9 * FMath::Pow(AngleDeg, 4.0);
	return FMath::Pow(10.0, -0.4 * Magnitude);
}

double USLSunMath::GetMoonLitShare01(double MoonAge01)
{
	return 0.5 * (1.0 - FMath::Cos(MoonAge01 * UE_DOUBLE_TWO_PI));
}

FQuat USLSunMath::GetStarRotation(double LatitudeDeg, int32 YearDay, double SolarHour)
{
	// Stundenwinkel des Frühlingspunkts, also die Sternzeit
	const double StarTimeRad = GetSunHourAngleRad(SolarHour) + FMath::DegreesToRadians(GetMeanLongitudeDeg(GetYearDays(YearDay, SolarHour)));
	const FVector SpringPoint = ToWorld(LatitudeDeg, 0.0, StarTimeRad);
	const FVector Pole = ToWorld(LatitudeDeg, UE_DOUBLE_HALF_PI, 0.0);
	return FQuat(FMatrix(SpringPoint, FVector::CrossProduct(Pole, SpringPoint), Pole, FVector::ZeroVector));
}

int32 USLSunMath::GetMonth(int32 YearDay)
{
	constexpr int32 DaysPerYear = 365;
	constexpr int32 LastDays[] = { 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365 };
	const int32 Day = ((YearDay - 1) % DaysPerYear + DaysPerYear) % DaysPerYear + 1;
	int32 Month = 0;
	while (Day > LastDays[Month])
	{
		++Month;
	}
	return Month;
}

double USLSunMath::GetHeightDeg(const FVector& Direction)
{
	return FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Direction.Z, -1.0, 1.0)));
}

double USLSunMath::SnapHours(double TotalHours, double StepDeg)
{
	const double StepHours = StepDeg / DegreesPerHour;
	return StepHours > 0.0 ? FMath::RoundToDouble(TotalHours / StepHours) * StepHours : TotalHours;
}
