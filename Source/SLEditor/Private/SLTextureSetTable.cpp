#include "SLTextureSetTable.h"

#include "Misc/Paths.h"
#include "SLCsvStructList.h"
#include "SLLog.h"
#include "UObject/Package.h"

USLTextureSetTable* USLTextureSetTable::Load()
{
	const FString FileName = FPaths::ProjectDir() / TEXT("SourceData/025_Materialien/SLTextureSets.csv");
	USLTextureSetTable* const Table = NewObject<USLTextureSetTable>(GetTransientPackage());
	if (!FSLCsvStructList::ReadFile(FileName, *Table, GET_MEMBER_NAME_CHECKED(USLTextureSetTable, Sets)))
	{
		return nullptr;
	}
	bool bOk = true;
	for (const FSLTextureSetRow& Row : Table->Sets)
	{
		const bool bEvenRows = (Row.RowShift01 <= 0.0f && Row.Pattern != ESLTexturePattern::Weave) || Row.RowCount % 2 == 0;
		if (!FMath::IsPowerOfTwo(Row.SizeCount) || !bEvenRows)
		{
			UE_LOG(LogSLEditor, Error, TEXT("SLTextureSets.csv: %s braucht eine Zweierpotenz bei SizeCount und eine gerade RowCount bei versetzten Reihen und Stoff"), *Row.Name.ToString());
			bOk = false;
		}
	}
	return bOk ? Table : nullptr;
}
