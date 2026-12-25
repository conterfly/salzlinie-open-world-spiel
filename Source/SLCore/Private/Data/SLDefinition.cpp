#include "Data/SLDefinition.h"

#include "Data/SLIdRules.h"

#if WITH_EDITOR
#include "Data/SLDataRules.h"
#include "Misc/DataValidation.h"
#endif

FPrimaryAssetId USLDefinition::GetPrimaryAssetId() const
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return FPrimaryAssetId();
	}
	// Ohne ID gilt der Asset-Name, damit das Asset im Editor sichtbar bleibt. Der Index lehnt es ab.
	return FPrimaryAssetId(GetClass()->GetFName(), Id.IsNone() ? GetFName() : Id);
}

#if WITH_EDITOR
EDataValidationResult USLDefinition::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult SuperResult = Super::IsDataValid(Context);

	TArray<FString> Problems = FSLDataRules::FindProblems(*this);

	const FString IdProblem = FSLIdRules::FindProblem(Id);
	if (!IdProblem.IsEmpty())
	{
		Problems.Add(IdProblem);
	}

	const UClass* DomainClass = GetClass();
	while (DomainClass != nullptr && !DomainClass->HasMetaData(TEXT("SLIdDomain")))
	{
		DomainClass = DomainClass->GetSuperClass();
	}
	if (DomainClass == nullptr)
	{
		Problems.Add(FString::Printf(TEXT("Klasse %s nennt keinen Bereich (meta = SLIdDomain)"), *GetClass()->GetName()));
	}
	else if (IdProblem.IsEmpty() && !FSLIdRules::HasDomain(Id, DomainClass->GetMetaData(TEXT("SLIdDomain"))))
	{
		Problems.Add(FString::Printf(TEXT("ID %s muss mit %s. beginnen"), *Id.ToString(), *DomainClass->GetMetaData(TEXT("SLIdDomain"))));
	}

	for (const FString& Problem : Problems)
	{
		Context.AddError(FText::FromString(Problem));
	}
	return Problems.IsEmpty() ? CombineDataValidationResults(SuperResult, EDataValidationResult::Valid) : EDataValidationResult::Invalid;
}
#endif
