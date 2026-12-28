#include "SLPlantShapeTable.h"

#include "Misc/Paths.h"
#include "SLCsvStructList.h"
#include "SLLog.h"
#include "SLTextureSetTable.h"
#include "UObject/Package.h"

namespace
{
	/** Prüft eine Zeile. Leer, wenn sie stimmt. */
	FString FindProblem(const USLPlantShapeTable& Table, const FSLPlantShapeRow& Row)
	{
		// Diese Formen brauchen Holz, Stacheln oder Dornen, auch wenn sie keinen Stamm haben.
		const bool bWood = Row.TrunkCm > 0.0f || Row.Form == ESLPlantForm::Pads || Row.FlowerForm == ESLFlowerForm::Cone;
		const bool bPetals = Row.FlowerForm != ESLFlowerForm::None && Row.FlowerForm != ESLFlowerForm::Fruit && Row.FlowerForm != ESLFlowerForm::Cone;
		const bool bSkirt = Row.Form == ESLPlantForm::Palm && Row.StubCount > 0;
		const bool bCore = Row.FlowerForm == ESLFlowerForm::Petals || Row.FlowerForm == ESLFlowerForm::Fruit || Row.LeafForm == ESLLeafForm::Dagger || bSkirt;
		const TPair<bool, FName> Needs[] = { { true, Row.Leaf }, { bWood, Row.Wood }, { bPetals, Row.Flower }, { bCore, Row.Core } };
		for (const TPair<bool, FName>& Need : Needs)
		{
			if (Need.Key && Table.FindLook(Need.Value) == nullptr)
			{
				return FString::Printf(TEXT("nennt das Aussehen %s, das in SLPlantLooks.csv fehlt"), *Need.Value.ToString());
			}
		}
		if (Row.GetVariantCount() < 1)
		{
			return TEXT("hat kein einziges Exemplar");
		}
		if (Row.Form == ESLPlantForm::Woody && Row.Growth.TallCount < 2)
		{
			return TEXT("braucht Growth.TallCount ab 2");
		}
		return Row.FlowerForm != ESLFlowerForm::None && Row.FlowerCm <= 0.0f ? TEXT("hat Blueten ohne Groesse") : FString();
	}
}

ESLPlantHabit FSLPlantShapeRow::GetHabit(int32 Variant) const
{
	if (Variant < OpenCount)
	{
		return ESLPlantHabit::Open;
	}
	return Variant < OpenCount + ForestCount ? ESLPlantHabit::Forest : ESLPlantHabit::Street;
}

USLPlantShapeTable* USLPlantShapeTable::Load()
{
	const FString Folder = FPaths::ProjectDir() / TEXT("SourceData/015_Vegetation");
	USLPlantShapeTable* const Table = NewObject<USLPlantShapeTable>(GetTransientPackage());
	Table->Textures = USLTextureSetTable::Load();
	if (Table->Textures == nullptr
		|| !FSLCsvStructList::ReadFile(Folder / TEXT("SLPlantShapes.csv"), *Table, GET_MEMBER_NAME_CHECKED(USLPlantShapeTable, Plants))
		|| !FSLCsvStructList::ReadFile(Folder / TEXT("SLPlantLooks.csv"), *Table, GET_MEMBER_NAME_CHECKED(USLPlantShapeTable, Looks)))
	{
		return nullptr;
	}
	bool bOk = true;
	for (const FSLPlantShapeRow& Row : Table->Plants)
	{
		const FString Problem = FindProblem(*Table, Row);
		if (!Problem.IsEmpty())
		{
			UE_LOG(LogSLEditor, Error, TEXT("SLPlantShapes.csv: %s %s"), *Row.Name.ToString(), *Problem);
			bOk = false;
		}
	}
	return bOk ? Table : nullptr;
}

const FSLPlantShapeRow* USLPlantShapeTable::FindPlant(FName Name) const
{
	return Plants.FindByPredicate([Name](const FSLPlantShapeRow& Row) { return Row.Name == Name; });
}

const FSLPlantLookRow* USLPlantShapeTable::FindLook(FName Name) const
{
	return Looks.FindByPredicate([Name](const FSLPlantLookRow& Row) { return Row.Name == Name; });
}

const FSLTextureSetRow* USLPlantShapeTable::FindBark(const FSLPlantShapeRow& Row) const
{
	const FSLPlantLookRow* const Look = FindLook(Row.Wood);
	return Look != nullptr && Textures != nullptr ? Textures->Sets.FindByPredicate([Look](const FSLTextureSetRow& Set) { return Set.Name == Look->TextureSet; }) : nullptr;
}
