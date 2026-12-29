#include "SLWetnessSettings.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

FSLSoilPoint FSLSoilRow::GetPoint(float MoisturePct) const
{
	const bool bIsDamp = MoisturePct >= DampPct;
	const FSLSoilPoint& Low = bIsDamp ? Damp : Dry;
	const FSLSoilPoint& High = bIsDamp ? Soaked : Damp;
	const float Share01 = FMath::Clamp(bIsDamp ? (MoisturePct - DampPct) / (SoakedPct - DampPct) : MoisturePct / DampPct, 0.0f, 1.0f);
	FSLSoilPoint Point;
	// Steifigkeit ändert sich über Größenordnungen, deshalb als Verhältnis gemischt.
	Point.StiffnessKpa = Low.StiffnessKpa * FMath::Pow(High.StiffnessKpa / Low.StiffnessKpa, Share01);
	Point.SoftDepthCm = FMath::Lerp(Low.SoftDepthCm, High.SoftDepthCm, Share01);
	Point.FrictionFactor = FMath::Lerp(Low.FrictionFactor, High.FrictionFactor, Share01);
	return Point;
}

const FSLSoilRow* USLWetnessSettings::FindSoil(const FGameplayTag& Type) const
{
	return Soils.FindByPredicate([&Type](const FSLSoilRow& Item) { return Item.Type == Type; });
}

float USLWetnessSettings::GetFrictionFactor(const FGameplayTag& Type, float WetnessPct) const
{
	const FSLWetFriction* const Row = WetFrictions.FindByPredicate([&Type](const FSLWetFriction& Item) { return Item.Type == Type; });
	const float WetFactor = Row != nullptr ? Row->WetFrictionFactor : FSLWetFriction().WetFrictionFactor;
	if (FrictionCurve.IsEmpty())
	{
		return FMath::Lerp(1.0f, WetFactor, FMath::Clamp(WetnessPct / 100.0f, 0.0f, 1.0f));
	}
	float Loss01 = FrictionCurve.Last().LossShare01;
	for (int32 Index = 0; Index < FrictionCurve.Num(); ++Index)
	{
		const FSLWetFrictionPoint& Right = FrictionCurve[Index];
		if (WetnessPct > Right.WetnessPct)
		{
			continue;
		}
		const FSLWetFrictionPoint& Left = FrictionCurve[FMath::Max(Index - 1, 0)];
		const float Range = Right.WetnessPct - Left.WetnessPct;
		Loss01 = Range > 0.0f ? FMath::Lerp(Left.LossShare01, Right.LossShare01, (WetnessPct - Left.WetnessPct) / Range) : Right.LossShare01;
		break;
	}
	return FMath::Lerp(1.0f, WetFactor, Loss01);
}

#if WITH_EDITOR
EDataValidationResult USLWetnessSettings::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};
	for (int32 Index = 1; Index < FrictionCurve.Num(); ++Index)
	{
		if (FrictionCurve[Index].WetnessPct <= FrictionCurve[Index - 1].WetnessPct)
		{
			AddProblem(FString::Printf(TEXT("FrictionCurve[%d]: WetnessPct muss von Zeile zu Zeile steigen"), Index));
		}
	}
	for (int32 Index = 0; Index < WetFrictions.Num(); ++Index)
	{
		const FGameplayTag& Type = WetFrictions[Index].Type;
		if (WetFrictions.IndexOfByPredicate([&Type](const FSLWetFriction& Item) { return Item.Type == Type; }) != Index)
		{
			AddProblem(FString::Printf(TEXT("WetFrictions[%d]: %s steht schon weiter oben"), Index, *Type.ToString()));
		}
	}
	for (int32 Index = 0; Index < Soils.Num(); ++Index)
	{
		const FGameplayTag& Type = Soils[Index].Type;
		if (Soils.IndexOfByPredicate([&Type](const FSLSoilRow& Item) { return Item.Type == Type; }) != Index)
		{
			AddProblem(FString::Printf(TEXT("Soils[%d]: %s steht schon weiter oben"), Index, *Type.ToString()));
		}
		if (WetFrictions.ContainsByPredicate([&Type](const FSLWetFriction& Item) { return Item.Type == Type; }))
		{
			AddProblem(FString::Printf(TEXT("Soils[%d]: %s steht auch in WetFrictions, dort zaehlt es nicht"), Index, *Type.ToString()));
		}
	}
	if (HeavyWetSec > WetSec)
	{
		AddProblem(TEXT("HeavyWetSec darf nicht groesser als WetSec sein"));
	}
	if (DrySunMin > DryOvercastMin || DryOvercastMin > DryNightMin)
	{
		AddProblem(TEXT("Trocknen dauert bei Sonne am kuerzesten und nachts am laengsten"));
	}
	if (OvercastLx >= SunLx)
	{
		AddProblem(TEXT("OvercastLx muss kleiner als SunLx sein"));
	}
	if (StartSoilMm > SoilCapacityMm)
	{
		AddProblem(TEXT("StartSoilMm ist mehr, als der Boden halten kann"));
	}
	return Result;
}
#endif
