// Macht aus einer Form ein Static Mesh mit Nanite und einfacher Kollision.

#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UPhysicalMaterial;
class UStaticMesh;
struct FSLMeshShape;
struct FSLPlantMesh;

struct SLEDITOR_API FSLStaticMeshWriter
{
	/** Liefert das Material eines Platzes, nullptr wenn es keins gibt. */
	using FMaterialSource = TFunctionRef<UMaterialInterface*(FName Slot)>;

	/** false mit Log-Fehler, wenn die Form offen ist oder ein Material fehlt. Surface darf bei Teilen ohne Kollision fehlen. */
	static bool Write(UStaticMesh& Mesh, const FSLMeshShape& Shape, FMaterialSource Materials, UPhysicalMaterial* Surface);

	/**
	 * Dasselbe für eine gewachsene Pflanze, mit weichen Kanten. Nanite erhält beim Vereinfachen die Fläche der Blätter, sonst werden
	 * Bäume in der Ferne kahl. Zweiter Satz Texturkoordinaten: U = Farbton des Blatts, V = Nummer des Asts aus FSLPlantLimb::Seed01.
	 */
	static bool Write(UStaticMesh& Mesh, const FSLPlantMesh& Plant, FMaterialSource Materials);
};
