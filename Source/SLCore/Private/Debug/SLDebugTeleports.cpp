#include "Debug/SLDebugTeleports.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

TArray<FSLDebugPlace> USLDebugTeleports::GetPlaces(FName Map) const
{
	return Places.FilterByPredicate([Map](const FSLDebugPlace& Place) { return Place.Map.IsNone() || Place.Map == Map; });
}

const FSLDebugPlace* USLDebugTeleports::FindPlace(FName Name, FName Map) const
{
	return Places.FindByPredicate([Name, Map](const FSLDebugPlace& Place) { return Place.Name == Name && (Place.Map.IsNone() || Place.Map == Map); });
}

#if WITH_EDITOR
EDataValidationResult USLDebugTeleports::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FSLDebugPlace& Place, const TCHAR* Problem)
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("%s: %s"), *Place.Name.ToString(), Problem)));
		Result = EDataValidationResult::Invalid;
	};

	for (const FSLDebugPlace& Place : Places)
	{
		if (Places.FindByPredicate([&Place](const FSLDebugPlace& Other) { return Other.Name == Place.Name && Other.Map == Place.Map; }) != &Place)
		{
			AddProblem(Place, TEXT("kommt auf derselben Karte mehrfach vor"));
		}
		if (Place.Name.ToString().Contains(TEXT(" ")))
		{
			AddProblem(Place, TEXT("Der Name darf kein Leerzeichen haben, sonst versteht ihn der Befehl nicht"));
		}
	}
	return Result;
}
#endif
