#include "SLCsvImporter.h"

#include "Data/SLDefinition.h"
#include "Data/SLIdRules.h"
#include "Misc/DataValidation.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "SLAssetWriter.h"
#include "SLCsvTable.h"
#include "SLDefinitionIdMap.h"
#include "SLLog.h"
#include "UObject/Package.h"

FSLCsvResult USLCsvImporter::ImportFile(const FString& FileName, UClass& DefinitionClass, const FString& Folder, ESLCsvMode Mode)
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *FileName))
	{
		FSLCsvResult Result;
		Result.Errors.Add({ 0, FString::Printf(TEXT("Datei nicht lesbar: %s"), *FileName) });
		UE_LOG(LogSLEditor, Error, TEXT("CSV-Import: %s"), *Result.Errors[0].Message);
		return Result;
	}

	const FSLCsvResult Result = ImportText(Text, DefinitionClass, Folder, Mode);
	for (const FSLCsvError& Error : Result.Errors)
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s(%d): %s"), *FileName, Error.Line, *Error.Message);
	}
	return Result;
}

FSLCsvResult USLCsvImporter::ImportText(const FString& Text, UClass& DefinitionClass, const FString& Folder, ESLCsvMode Mode)
{
	FSLCsvResult Result;
	if (!DefinitionClass.IsChildOf(USLDefinition::StaticClass()) || DefinitionClass.HasAnyClassFlags(CLASS_Abstract))
	{
		Result.Errors.Add({ 0, FString::Printf(TEXT("%s ist keine Definitionsklasse"), *DefinitionClass.GetName()) });
		return Result;
	}

	FSLCsvTable Table;
	FString Problem;
	if (!Table.Parse(Text, Problem))
	{
		Result.Errors.Add({ 0, Problem });
		return Result;
	}

	Columns.Map(DefinitionClass, Table, Result.Errors);
	IdColumn = Columns.Find(GET_MEMBER_NAME_CHECKED(USLDefinition, Id));
	if (IdColumn == INDEX_NONE)
	{
		Result.Errors.Add({ 1, TEXT("Die Spalte Id fehlt") });
		return Result;
	}

	const FSLDefinitionIdMap IdMap = FSLDefinitionIdMap::Build();
	PackagesById.Reset();
	IdsInFile.Reset();
	for (const FSLCsvTable::FRow& Row : Table.GetRows())
	{
		// Nur IDs aus dieser Datei nachschlagen, das hält den Import bei vielen Assets schnell.
		const FName Id = Row.Cells.IsValidIndex(IdColumn) && Row.Cells[IdColumn].Len() <= FSLIdRules::MaxLength ? FName(*Row.Cells[IdColumn]) : NAME_None;
		const TArray<FString> Paths = IdMap.FindPaths(Id);
		if (!Paths.IsEmpty())
		{
			PackagesById.Add(Id, FPackageName::ObjectPathToPackageName(Paths[0]));
		}
	}

	for (const FSLCsvTable::FRow& Row : Table.GetRows())
	{
		for (const FString& RowProblem : ImportRow(Row.Cells, DefinitionClass, Folder, Mode, Result))
		{
			Result.Errors.Add({ Row.Line, RowProblem });
		}
	}
	return Result;
}

TArray<FString> USLCsvImporter::ImportRow(const TArray<FString>& Cells, UClass& DefinitionClass, const FString& Folder, ESLCsvMode Mode, FSLCsvResult& Result)
{
	if (Cells.Num() != Columns.Num())
	{
		return { FString::Printf(TEXT("%d Zellen statt %d"), Cells.Num(), Columns.Num()) };
	}

	const FString& IdText = Cells[IdColumn];
	if (IdText.Len() > FSLIdRules::MaxLength)
	{
		return { FString::Printf(TEXT("ID %s hat %d Zeichen, erlaubt sind %d"), *IdText, IdText.Len(), FSLIdRules::MaxLength) };
	}
	const FName Id(*IdText);
	const FString IdProblem = FSLIdRules::FindProblem(Id);
	if (!IdProblem.IsEmpty())
	{
		return { IdProblem };
	}

	bool bAlreadyInFile = false;
	IdsInFile.Add(Id, &bAlreadyInFile);
	if (bAlreadyInFile)
	{
		return { FString::Printf(TEXT("ID %s kommt in der Datei schon vor"), *IdText) };
	}

	const FString PackageName = Folder / FSLIdRules::MakeAssetName(Id);
	const FString* const UsedPackage = PackagesById.Find(Id);
	if (UsedPackage != nullptr && *UsedPackage != PackageName)
	{
		return { FString::Printf(TEXT("ID %s gehoert schon zu %s"), *IdText, **UsedPackage) };
	}

	const bool bExists = FSLAssetWriter::Exists(PackageName);
	if (bExists && Mode == ESLCsvMode::OnlyNew)
	{
		++Result.SkippedCount;
		return {};
	}
	UObject* Asset = bExists ? FSLAssetWriter::Load(PackageName, &DefinitionClass) : nullptr;
	if (bExists && Asset == nullptr)
	{
		return { FString::Printf(TEXT("%s ist vorhanden, aber kein %s"), *PackageName, *DefinitionClass.GetName()) };
	}

	// Erst an einer Kopie prüfen, damit eine fehlerhafte Zeile kein Asset halb ändert.
	UObject* const Probe = Asset != nullptr
		? DuplicateObject<UObject>(Asset, GetTransientPackage())
		: NewObject<UObject>(GetTransientPackage(), &DefinitionClass);
	TArray<FString> Problems = Columns.Fill(Probe, Cells, IdText);
	if (Problems.IsEmpty())
	{
		FDataValidationContext Context;
		if (Probe->IsDataValid(Context) == EDataValidationResult::Invalid)
		{
			TArray<FText> Warnings;
			TArray<FText> Errors;
			Context.SplitIssues(Warnings, Errors);
			for (const FText& Error : Errors)
			{
				Problems.Add(Error.ToString());
			}
		}
	}
	if (!Problems.IsEmpty())
	{
		return Problems;
	}

	if (Asset == nullptr)
	{
		Asset = FSLAssetWriter::Create(PackageName, &DefinitionClass);
	}
	Columns.Fill(Asset, Cells, IdText);
	if (!FSLAssetWriter::Save(*Asset))
	{
		return { FString::Printf(TEXT("%s ist nicht speicherbar"), *PackageName) };
	}
	++(bExists ? Result.UpdatedCount : Result.CreatedCount);
	return {};
}
