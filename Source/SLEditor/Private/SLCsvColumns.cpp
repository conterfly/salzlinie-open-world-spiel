#include "SLCsvColumns.h"

#include "SLCsvTable.h"
#include "SLCsvValue.h"
#include "UObject/UnrealType.h"

void FSLCsvColumns::Map(const UStruct& Type, const FSLCsvTable& Table, TArray<FSLCsvError>& OutErrors)
{
	bDecimalComma = Table.UsesDecimalComma();
	Fields.Reset();
	for (const FString& FieldName : Table.GetHeader())
	{
		const FProperty* Field = FieldName.Len() < NAME_SIZE ? FindFProperty<FProperty>(&Type, *FieldName) : nullptr;
		if (Field == nullptr || !Field->HasAnyPropertyFlags(CPF_Edit))
		{
			OutErrors.Add({ 1, FString::Printf(TEXT("Spalte %s gibt es in %s nicht, sie wird ignoriert"), *FieldName, *Type.GetName()) });
			Field = nullptr;
		}
		else if (Fields.Contains(Field))
		{
			OutErrors.Add({ 1, FString::Printf(TEXT("Spalte %s ist doppelt, die zweite wird ignoriert"), *FieldName) });
			Field = nullptr;
		}
		Fields.Add(Field);
	}
}

int32 FSLCsvColumns::Find(FName FieldName) const
{
	return Fields.IndexOfByPredicate([FieldName](const FProperty* Field) { return Field != nullptr && Field->GetFName() == FieldName; });
}

TArray<FString> FSLCsvColumns::Fill(void* Container, const TArray<FString>& Cells, const FString& TextKey) const
{
	if (Cells.Num() != Fields.Num())
	{
		return { FString::Printf(TEXT("%d Zellen statt %d"), Cells.Num(), Fields.Num()) };
	}

	TArray<FString> Problems;
	for (int32 Column = 0; Column < Fields.Num(); ++Column)
	{
		const FProperty* const Field = Fields[Column];
		if (Field == nullptr || Cells[Column].IsEmpty())
		{
			continue;
		}
		// Fester Schlüssel, damit Übersetzungen einen erneuten Import überstehen.
		const FString Problem = FSLCsvValue::Set(*Field, Field->ContainerPtrToValuePtr<void>(Container), Cells[Column], TextKey + TEXT(".") + Field->GetName(), bDecimalComma);
		if (!Problem.IsEmpty())
		{
			Problems.Add(FString::Printf(TEXT("Spalte %s: %s"), *Field->GetName(), *Problem));
		}
	}
	return Problems;
}
