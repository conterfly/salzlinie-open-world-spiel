#include "SLCsvStructList.h"

#include "Misc/FileHelper.h"
#include "SLCsvColumns.h"
#include "SLCsvTable.h"
#include "SLLog.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

bool FSLCsvStructList::ReadFile(const FString& FileName, UObject& Asset, FName ListName)
{
	const FArrayProperty* const List = FindFProperty<FArrayProperty>(Asset.GetClass(), ListName);
	const FStructProperty* const Item = List != nullptr ? CastField<FStructProperty>(List->Inner) : nullptr;
	if (Item == nullptr)
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s hat keine Struct-Liste %s"), *Asset.GetClass()->GetName(), *ListName.ToString());
		return false;
	}

	FString Text;
	FString Problem;
	FSLCsvTable Table;
	if (!FFileHelper::LoadFileToString(Text, *FileName))
	{
		Problem = TEXT("Datei nicht lesbar");
	}
	else
	{
		Table.Parse(Text, Problem);
	}
	if (!Problem.IsEmpty())
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s: %s"), *FileName, *Problem);
		return false;
	}

	TArray<FSLCsvError> Errors;
	FSLCsvColumns Columns;
	Columns.Map(*Item->Struct, Table, Errors);

	// Erst ein Probe-Objekt füllen, damit eine fehlerhafte Datei das Asset nicht halb ändert.
	UObject* const Probe = NewObject<UObject>(GetTransientPackage(), Asset.GetClass());
	const TArray<FSLCsvTable::FRow>& Rows = Table.GetRows();
	FScriptArrayHelper NewList(List, List->ContainerPtrToValuePtr<void>(Probe));
	NewList.EmptyAndAddValues(Rows.Num());
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FString TextKey = FString::Printf(TEXT("%s.%d"), *Asset.GetName(), Index);
		for (const FString& RowProblem : Columns.Fill(NewList.GetRawPtr(Index), Rows[Index].Cells, TextKey))
		{
			Errors.Add({ Rows[Index].Line, RowProblem });
		}
	}
	if (Errors.IsEmpty())
	{
		List->CopyCompleteValue_InContainer(&Asset, Probe);
	}

	for (const FSLCsvError& Error : Errors)
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s(%d): %s"), *FileName, Error.Line, *Error.Message);
	}
	return Errors.IsEmpty();
}
