#include "SLPartShapeTable.h"

#include "Misc/Paths.h"
#include "SLCsvStructList.h"
#include "SLLog.h"
#include "SLPartCatalog.h"
#include "UObject/Package.h"

USLPartShapeTable* USLPartShapeTable::Load()
{
	const FString Folder = FPaths::ProjectDir() / TEXT("SourceData/013_Gebaeude");
	USLPartShapeTable* const Table = NewObject<USLPartShapeTable>(GetTransientPackage());
	const bool bRead = FSLCsvStructList::ReadFile(Folder / TEXT("SLOpenings.csv"), *Table, GET_MEMBER_NAME_CHECKED(USLPartShapeTable, Openings))
		&& FSLCsvStructList::ReadFile(Folder / TEXT("SLCornices.csv"), *Table, GET_MEMBER_NAME_CHECKED(USLPartShapeTable, Cornices))
		&& FSLCsvStructList::ReadFile(Folder / TEXT("SLFacadeMaterials.csv"), *Table, GET_MEMBER_NAME_CHECKED(USLPartShapeTable, Materials));
	if (!bRead)
	{
		return nullptr;
	}

	bool bComplete = true;
	for (const FSLPartInfo& Part : FSLPartCatalog::GetAll())
	{
		const FString Name = Part.Name.ToString();
		const bool bNeedsOpening = Name.StartsWith(TEXT("Window_")) || Name.StartsWith(TEXT("Door_"));
		const bool bNeedsCornice = Name.StartsWith(TEXT("Cornice_")) && !Name.EndsWith(TEXT("Corner"));
		if ((bNeedsOpening && Table->FindOpening(Part.Name) == nullptr) || (bNeedsCornice && Table->FindCornice(Part.Name) == nullptr))
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s: Zeile fuer %s fehlt"), bNeedsOpening ? TEXT("SLOpenings.csv") : TEXT("SLCornices.csv"), *Name);
			bComplete = false;
		}
	}
	return bComplete ? Table : nullptr;
}

const FSLOpeningRow* USLPartShapeTable::FindOpening(FName Part) const
{
	return Openings.FindByPredicate([Part](const FSLOpeningRow& Row) { return Row.Part == Part; });
}

const FSLCorniceRow* USLPartShapeTable::FindCornice(FName Part) const
{
	return Cornices.FindByPredicate([Part](const FSLCorniceRow& Row) { return Row.Part == Part; });
}
