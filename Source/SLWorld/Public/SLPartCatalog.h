// Verzeichnis aller Bauteile. Die Meshes heißen SM_ + Name und stehen in DA_BuildingKit.

#pragma once

#include "CoreMinimal.h"
#include "SLBuildingTypes.h"

enum class ESLPartKind : uint8
{
	/** Fassadenteil in der Wandebene. */
	Panel,
	/** Giebel über der Wand. */
	Gable,
	/** Dachfläche. */
	Roof,
	/** Anbauteil ohne Einfluss auf die Dichtheit der Fassade. */
	Detail,
	/** Fahrbahn, Bordstein, Gehweg und Hof. Nur diese Teile haben eine eigene Kollision. */
	Street
};

struct FSLPartInfo
{
	FName Name;
	ESLPartKind Kind = ESLPartKind::Detail;

	/** Breite, Tiefe und Höhe der Grundform. 0 bei Anbauteilen. */
	FVector SizeCm = FVector::ZeroVector;

	/** Grundform als Quader, zugleich Platzhalter für ein fehlendes Mesh. */
	SLWORLD_API FBox GetBox() const;
};

struct SLWORLD_API FSLPartCatalog
{
	static const TArray<FSLPartInfo>& GetAll();

	/** nullptr bei unbekanntem Namen. */
	static const FSLPartInfo* Find(FName Name);

	/** Name eines Teils, das es je Stil gibt, z. B. Window_Brick_A. */
	static FName MakeName(const TCHAR* Group, ESLBuildingStyle Style, const TCHAR* Variant);

	/** Brick, Plaster oder Concrete. */
	static const TCHAR* GetStyleName(ESLBuildingStyle Style);

	static TConstArrayView<ESLBuildingStyle> GetStyles();

	/** Ground, Wall und Trim sehen in jedem Stil anders aus: Aus Wall wird z. B. Brick_Wall. Andere Namen bleiben. */
	static FName GetMaterialName(FName Slot, ESLBuildingStyle Style);
};
