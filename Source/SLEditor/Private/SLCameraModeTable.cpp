#include "SLCameraModeTable.h"

#include "Misc/Paths.h"
#include "SLCsvStructList.h"
#include "UObject/Package.h"

USLCameraModeTable* USLCameraModeTable::Load()
{
	const FString FileName = FPaths::ProjectDir() / TEXT("SourceData/029_Kamera/SLCameraModes.csv");
	USLCameraModeTable* const Table = NewObject<USLCameraModeTable>(GetTransientPackage());
	return FSLCsvStructList::ReadFile(FileName, *Table, GET_MEMBER_NAME_CHECKED(USLCameraModeTable, Modes)) ? Table : nullptr;
}
