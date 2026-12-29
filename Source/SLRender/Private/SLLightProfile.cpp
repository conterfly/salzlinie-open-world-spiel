#include "SLLightProfile.h"

#include "Algo/BinarySearch.h"

namespace
{
	/** Stelle in einer aufsteigenden Liste, mit Bruchteil bis zur nächsten. */
	double FindAnglePosition(const TArray<float>& Angles, double AngleDeg)
	{
		const int32 Next = Algo::UpperBound(Angles, static_cast<float>(AngleDeg));
		if (Next <= 0)
		{
			return 0.0;
		}
		if (Next >= Angles.Num())
		{
			return Angles.Num() - 1.0;
		}
		const double Low = Angles[Next - 1];
		return Next - 1 + (AngleDeg - Low) / (Angles[Next] - Low);
	}
}

double FSLLightProfile::GetCd(double Vertical, double Horizontal) const
{
	if (!IsValid())
	{
		return 0.0;
	}
	double Turn = FMath::Fmod(Horizontal, 360.0);
	Turn += Turn < 0.0 ? 360.0 : 0.0;
	const double LastTurn = HorizontalDeg.Last();
	if (LastTurn > 0.0 && Turn > LastTurn)
	{
		// Jeder zweite Abschnitt ist gespiegelt.
		const int32 Section = FMath::FloorToInt32(Turn / LastTurn);
		const double Rest = Turn - Section * LastTurn;
		Turn = Section % 2 != 0 ? LastTurn - Rest : Rest;
	}
	const double Column = FindAnglePosition(HorizontalDeg, Turn);
	const double Row = FindAnglePosition(VerticalDeg, FMath::Clamp(Vertical, 0.0, 180.0));
	const int32 Left = FMath::FloorToInt32(Column);
	const int32 Low = FMath::FloorToInt32(Row);
	const auto Read = [this](int32 AtColumn, int32 AtRow)
	{
		return static_cast<double>(IntensityCd[FMath::Min(AtColumn, HorizontalDeg.Num() - 1) * VerticalDeg.Num() + FMath::Min(AtRow, VerticalDeg.Num() - 1)]);
	};
	return FMath::Lerp(FMath::Lerp(Read(Left, Low), Read(Left, Low + 1), Row - Low), FMath::Lerp(Read(Left + 1, Low), Read(Left + 1, Low + 1), Row - Low), Column - Left);
}

double FSLLightProfile::GetCdTowards(const FVector& LocalDirection) const
{
	const FVector Direction = LocalDirection.GetSafeNormal();
	const double Vertical = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Direction.X, -1.0, 1.0)));
	const double Horizontal = FMath::RadiansToDegrees(FMath::Atan2(-Direction.Z, Direction.Y));
	return GetCd(Vertical, Horizontal);
}

double FSLLightProfile::GetFluxLm() const
{
	if (!IsValid())
	{
		return 0.0;
	}
	// Halbe Grad genügen auch für die scharfe Grenze eines Abblendlichts, zur Achse hin feiner.
	constexpr int32 RowCount = 720;
	constexpr int32 ColumnCount = 180;
	double Flux = 0.0;
	double LowDeg = 0.0;
	for (int32 Row = 0; Row < RowCount; ++Row)
	{
		// Quadratisch verteilt: Bei Scheinwerfern steckt fast alles in den ersten Grad.
		const double HighDeg = 180.0 * FMath::Square((Row + 1.0) / RowCount);
		const double RingSr = UE_DOUBLE_TWO_PI * (FMath::Cos(FMath::DegreesToRadians(LowDeg)) - FMath::Cos(FMath::DegreesToRadians(HighDeg)));
		for (int32 Column = 0; Column < ColumnCount; ++Column)
		{
			Flux += GetCd((LowDeg + HighDeg) / 2.0, (Column + 0.5) * 360.0 / ColumnCount) * RingSr / ColumnCount;
		}
		LowDeg = HighDeg;
	}
	return Flux;
}

double FSLLightProfile::GetPeakCd() const
{
	double Peak = 0.0;
	for (const float Value : IntensityCd)
	{
		Peak = FMath::Max(Peak, static_cast<double>(Value));
	}
	return Peak;
}
