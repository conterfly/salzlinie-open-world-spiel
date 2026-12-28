#include "SLMeasure.h"

#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"

double FSLMeasure::GetDeviationPct() const
{
	return FMath::IsNearlyZero(Mean) ? 0.0 : 100.0 * Deviation / FMath::Abs(Mean);
}

double FSLMeasure::GetSpreadPct() const
{
	return FMath::IsNearlyZero(Mean) ? 0.0 : 100.0 * (Max - Min) / FMath::Abs(Mean);
}

FSLMeasure FSLMeasure::Summarize(TConstArrayView<double> Values)
{
	FSLMeasure Result;
	if (Values.IsEmpty())
	{
		return Result;
	}
	Result.RunCount = Values.Num();
	Result.Min = Values[0];
	Result.Max = Values[0];
	double Sum = 0.0;
	for (const double Value : Values)
	{
		Sum += Value;
		Result.Min = FMath::Min(Result.Min, Value);
		Result.Max = FMath::Max(Result.Max, Value);
	}
	Result.Mean = Sum / Values.Num();

	double SquareSum = 0.0;
	for (const double Value : Values)
	{
		SquareSum += FMath::Square(Value - Result.Mean);
	}
	Result.Deviation = Values.Num() > 1 ? FMath::Sqrt(SquareSum / (Values.Num() - 1)) : 0.0;
	return Result;
}

FSLMeasure FSLMeasure::Repeat(TFunctionRef<double()> GetValue, int32 InRunCount)
{
	GetValue();
	TArray<double> Values;
	for (int32 Run = 0; Run < InRunCount; ++Run)
	{
		Values.Add(GetValue());
	}
	return Summarize(Values);
}

FSLMeasure FSLMeasure::TimeMs(TFunctionRef<void()> Work, int32 InRunCount)
{
	return Repeat([&Work]()
	{
		const double StartSec = FPlatformTime::Seconds();
		Work();
		return (FPlatformTime::Seconds() - StartSec) * 1000.0;
	}, InRunCount);
}

bool FSLMeasure::Check(FAutomationTestBase& Test, const TCHAR* What, const TCHAR* Unit, double MaxMean) const
{
	Test.AddInfo(FString::Printf(TEXT("%s: Mittel %.4f %s aus %d Laeufen, von %.4f bis %.4f, Abweichung %.1f %%"),
		What, Mean, Unit, RunCount, Min, Max, GetDeviationPct()));
	if (GetDeviationPct() > MaxDeviationPct)
	{
		Test.AddInfo(FString::Printf(TEXT("%s: Die Laeufe weichen um mehr als %.0f %% ab, wahrscheinlich war der Rechner nicht im Leerlauf"), What, MaxDeviationPct));
	}
	return Test.TestTrue(FString::Printf(TEXT("%s: %.4f %s, erlaubt %.4f"), What, Mean, Unit, MaxMean), Mean <= MaxMean);
}
