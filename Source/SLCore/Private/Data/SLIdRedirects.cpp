#include "Data/SLIdRedirects.h"

#if WITH_EDITOR

#include "Data/SLIdRules.h"
#include "Misc/DataValidation.h"

EDataValidationResult USLIdRedirects::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult SuperResult = Super::IsDataValid(Context);

	TArray<FString> Problems;
	for (const TPair<FName, FName>& Redirect : Redirects)
	{
		for (const FName Id : { Redirect.Key, Redirect.Value })
		{
			const FString IdProblem = FSLIdRules::FindProblem(Id);
			if (!IdProblem.IsEmpty())
			{
				Problems.Add(IdProblem);
			}
		}

		int32 Steps = 0;
		for (const FName* Next = &Redirect.Value; Next != nullptr && Steps <= FSLIdRules::MaxRedirects; Next = Redirects.Find(*Next))
		{
			++Steps;
		}
		if (Steps > FSLIdRules::MaxRedirects)
		{
			Problems.Add(FString::Printf(TEXT("Weiterleitung ab %s ist ein Kreis oder laenger als %d Schritte"), *Redirect.Key.ToString(), FSLIdRules::MaxRedirects));
		}
	}

	for (const FString& Problem : Problems)
	{
		Context.AddError(FText::FromString(Problem));
	}
	return Problems.IsEmpty() ? CombineDataValidationResults(SuperResult, EDataValidationResult::Valid) : EDataValidationResult::Invalid;
}

#endif
