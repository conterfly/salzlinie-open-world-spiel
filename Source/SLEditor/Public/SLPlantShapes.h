// Formt Platzhalter-Pflanzen aus Tabellenwerten: Blätter und Halme als echte Flächen, nichts Durchsichtiges.
//
// Die Eckfarben steuern den Wind in M_Foliage: Rot = Stamm, Grün = Ast, Blau = Blatt, Alpha = Takt des Asts.

#pragma once

#include "CoreMinimal.h"

struct FSLMeshShape;
struct FSLPlantShapeRow;

struct SLEDITOR_API FSLPlantShapes
{
	/** Pivot am Boden in der Mitte. Bäume und Büsche haben Kollision, Gras und Bodendecker nicht. */
	static FSLMeshShape Build(const FSLPlantShapeRow& Row);

	/** Baumscheibe: Erde in einem Rahmen, Oberkante knapp über dem Gehweg. */
	static FSLMeshShape BuildPit(double SizeCm);

	/** Materialplätze der Baumscheibe. */
	static const FName PitFrameSlot;
	static const FName PitSoilSlot;
};
