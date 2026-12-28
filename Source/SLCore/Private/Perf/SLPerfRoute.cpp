#include "Perf/SLPerfRoute.h"

#include "Misc/PackageName.h"
#include "UObject/SoftObjectPath.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

USLPerfRoute* USLPerfRoute::Load(const TCHAR* PackageName)
{
	if (!FPackageName::DoesPackageExist(PackageName))
	{
		return nullptr;
	}
	const FSoftObjectPath Path(FString::Printf(TEXT("%s.%s"), PackageName, *FPackageName::GetShortName(PackageName)));
	return Cast<USLPerfRoute>(Path.TryLoad());
}

#if WITH_EDITOR

EDataValidationResult USLPerfRoute::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};

	if (Points.Num() < MinPointCount)
	{
		AddProblem(FString::Printf(TEXT("%d Punkte, noetig sind %d"), Points.Num(), MinPointCount));
	}
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		constexpr double MinStepCm = 1.0;
		if (Points.Num() > 1 && FVector::Dist(Points[Index], Points[(Index + 1) % Points.Num()]) < MinStepCm)
		{
			AddProblem(FString::Printf(TEXT("Punkt %d liegt auf dem naechsten, dort fehlt die Blickrichtung"), Index));
		}
	}
	return Result;
}

#endif
