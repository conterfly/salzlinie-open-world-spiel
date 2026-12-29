#include "SLCsvColumns.h"

#include "SLCsvTable.h"
#include "SLCsvValue.h"
#include "UObject/UnrealType.h"

void FSLCsvColumns::Map(const UStruct& Type, const FSLCsvTable& Table, TArray<FSLCsvError>& OutErrors, int32 FirstColumn)
{
	bDecimalComma = Table.UsesDecimalComma();
	Fields.Reset();
	for (const FString& FieldName : Table.GetHeader())
	{
		if (Fields.Num() < FirstColumn)
		{
			Fields.Emplace();
			continue;
		}
		FPath Field = FindPath(Type, FieldName);
		if (Field.IsEmpty())
		{
			OutErrors.Add({ 1, FString::Printf(TEXT("Spalte %s gibt es in %s nicht, sie wird ignoriert"), *FieldName, *Type.GetName()) });
		}
		else if (Fields.Contains(Field))
		{
			OutErrors.Add({ 1, FString::Printf(TEXT("Spalte %s ist doppelt, die zweite wird ignoriert"), *FieldName) });
			Field.Reset();
		}
		Fields.Add(MoveTemp(Field));
	}
}

FSLCsvColumns::FPath FSLCsvColumns::FindPath(const UStruct& Type, const FString& Name)
{
	TArray<FString> Steps;
	Name.ParseIntoArray(Steps, TEXT("."), /*bCullEmpty*/ false);
	FPath Path;
	const UStruct* Owner = &Type;
	for (const FString& Step : Steps)
	{
		const FProperty* const Field = Owner != nullptr && Step.Len() < NAME_SIZE ? FindFProperty<FProperty>(Owner, *Step) : nullptr;
		if (Field == nullptr || !Field->HasAnyPropertyFlags(CPF_Edit))
		{
			return FPath();
		}
		Path.Add(Field);
		const FStructProperty* const Struct = CastField<FStructProperty>(Field);
		Owner = Struct != nullptr ? Struct->Struct.Get() : nullptr;
	}
	return Path;
}

int32 FSLCsvColumns::Find(FName FieldName) const
{
	return Fields.IndexOfByPredicate([FieldName](const FPath& Path) { return Path.Num() == 1 && Path[0]->GetFName() == FieldName; });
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
		if (Fields[Column].IsEmpty() || Cells[Column].IsEmpty())
		{
			continue;
		}
		void* Value = Container;
		FString Name;
		for (const FProperty* const Step : Fields[Column])
		{
			Value = Step->ContainerPtrToValuePtr<void>(Value);
			Name += (Name.IsEmpty() ? TEXT("") : TEXT(".")) + Step->GetName();
		}
		// Fester Schlüssel, damit Übersetzungen einen erneuten Import überstehen.
		const FString Problem = FSLCsvValue::Set(*Fields[Column].Last(), Value, Cells[Column], TextKey + TEXT(".") + Name, bDecimalComma);
		if (!Problem.IsEmpty())
		{
			Problems.Add(FString::Printf(TEXT("Spalte %s: %s"), *Name, *Problem));
		}
	}
	return Problems;
}
