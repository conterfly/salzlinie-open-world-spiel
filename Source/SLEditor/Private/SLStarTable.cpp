#include "SLStarTable.h"

#include "Misc/Paths.h"
#include "SLCsvStructList.h"
#include "UObject/Package.h"

USLStarTable* USLStarTable::Load()
{
	const FString FileName = FPaths::ProjectDir() / TEXT("SourceData/022_Himmel-und-Wolken/SLStarCatalog.csv");
	USLStarTable* const Table = NewObject<USLStarTable>(GetTransientPackage());
	return FSLCsvStructList::ReadFile(FileName, *Table, GET_MEMBER_NAME_CHECKED(USLStarTable, Stars)) ? Table : nullptr;
}
