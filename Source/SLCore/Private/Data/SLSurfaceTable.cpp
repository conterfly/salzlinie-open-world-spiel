#include "Data/SLSurfaceTable.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FSLSurfaceRow* USLSurfaceTable::FindRow(const FGameplayTag& Type) const
{
	return Rows.FindByPredicate([&Type](const FSLSurfaceRow& Row) { return Row.Type == Type; });
}

#if WITH_EDITOR
EDataValidationResult USLSurfaceTable::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	for (const FSLSurfaceRow& Row : Rows)
	{
		if (Row.Type.IsValid() && FindRow(Row.Type) != &Row)
		{
			Context.AddError(FText::FromString(FString::Printf(TEXT("%s kommt mehrfach vor"), *Row.Type.ToString())));
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif
