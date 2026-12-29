#include "SLCsvObjects.h"
#include "Misc/FileHelper.h"
#include "SLLog.h"

bool FSLCsvObjects::Read(const FString& InFileName, const UClass& Class)
{
	FileName = InFileName;
	FString Text;
	FString Problem;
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
	Columns.Map(Class, Table, Errors, /*FirstColumn*/ 1);
	for (const FSLCsvError& Error : Errors)
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s(%d): %s"), *FileName, Error.Line, *Error.Message);
	}
	return Errors.IsEmpty();
}

TArray<FString> FSLCsvObjects::GetNames() const
{
	TArray<FString> Names;
	for (const FSLCsvTable::FRow& Row : Table.GetRows())
	{
		Names.Add(Row.Cells[0]);
	}
	return Names;
}

bool FSLCsvObjects::Fill(const FString& Name, UObject& Asset) const
{
	const FSLCsvTable::FRow* const Row = Table.GetRows().FindByPredicate([&Name](const FSLCsvTable::FRow& Candidate) { return Candidate.Cells[0] == Name; });
	if (Row == nullptr)
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s: Zeile %s fehlt"), *FileName, *Name);
		return false;
	}
	const TArray<FString> Problems = Columns.Fill(&Asset, Row->Cells, Asset.GetName());
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s(%d): %s"), *FileName, Row->Line, *Problem);
	}
	return Problems.IsEmpty();
}
