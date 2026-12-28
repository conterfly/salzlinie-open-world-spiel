// Baut die Pflanzen aus SourceData/015_Vegetation. Jedes Exemplar wächst einzeln, jedes Blatt ist eine echte Fläche.
//
// Holz wächst Jahr für Jahr zum Licht (FSLTreeGrowth), Palmen, Kakteen und Gräser folgen dem Bauplan ihrer Art.

#pragma once

#include "CoreMinimal.h"
#include "SLPlantMesh.h"

class USLPlantShapeTable;
struct FSLMeshShape;
struct FSLPlantShapeRow;

struct SLEDITOR_API FSLPlantShapes
{
	/**
	 * Ein Exemplar, Variant von 0 bis GetVariantCount() - 1. Dieselbe Zahl ergibt immer dieselbe Pflanze.
	 * Pivot am Boden in der Mitte. Bäume, Büsche und Kakteen haben Kollision, Gras und Bodendecker nicht.
	 */
	static FSLPlantMesh Build(const USLPlantShapeTable& Table, const FSLPlantShapeRow& Row, int32 Variant);

	/** Baumscheibe: Erde in einem Rahmen, Oberkante knapp über dem Gehweg. */
	static FSLMeshShape BuildPit(double SizeCm);

	/** Materialplätze der Baumscheibe. */
	static const FName PitFrameSlot;
	static const FName PitSoilSlot;
};
