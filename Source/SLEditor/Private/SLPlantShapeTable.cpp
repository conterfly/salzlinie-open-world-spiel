#include "SLPlantShapeTable.h"

#include "Misc/Paths.h"
#include "SLCsvStructList.h"
#include "SLLog.h"
#include "UObject/Package.h"

USLPlantShapeTable* USLPlantShapeTable::Load()
{
	const FString Folder = FPaths::ProjectDir() / TEXT("SourceData/015_Vegetation");
	USLPlantShapeTable* const Table = NewObject<USLPlantShapeTable>(GetTransientPackage());
	if (!FSLCsvStructList::ReadFile(Folder / TEXT("SLPlantShapes.csv"), *Table, GET_MEMBER_NAME_CHECKED(USLPlantShapeTable, Plants))
		|| !FSLCsvStructList::ReadFile(Folder / TEXT("SLPlantLooks.csv"), *Table, GET_MEMBER_NAME_CHECKED(USLPlantShapeTable, Looks)))
	{
		return nullptr;
	}
	bool bOk = true;
	const auto CheckLook = [Table, &bOk](const FSLPlantShapeRow& Row, FName Look)
	{
		if (!Table->Looks.ContainsByPredicate([Look](const FSLPlantLookRow& Candidate) { return Candidate.Name == Look; }))
		{
			UE_LOG(LogSLEditor, Error, TEXT("SLPlantShapes.csv: %s nennt das Aussehen %s, das in SLPlantLooks.csv fehlt"), *Row.Name.ToString(), *Look.ToString());
			bOk = false;
		}
	};
	for (const FSLPlantShapeRow& Row : Table->Plants)
	{
		CheckLook(Row, Row.Leaf);
		if (Row.TrunkCm > 0.0f)
		{
			CheckLook(Row, Row.Wood);
		}
		if (Row.FlowerShare01 > 0.0f)
		{
			CheckLook(Row, Row.Flower);
		}
	}
	return bOk ? Table : nullptr;
}

const FSLPlantShapeRow* USLPlantShapeTable::FindPlant(FName Name) const
{
	return Plants.FindByPredicate([Name](const FSLPlantShapeRow& Row) { return Row.Name == Name; });
}
