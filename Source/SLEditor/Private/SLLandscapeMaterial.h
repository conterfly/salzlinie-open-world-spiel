// Baut den Graphen von M_Landscape: je Oberfläche eine Ebene mit Farbe, Normale und ORM-Textur.

#pragma once

#include "CoreMinimal.h"

class UMaterial;
class USLSurfaceTable;

struct FSLLandscapeMaterial
{
	/**
	 * Je Ebene entstehen die Parameter <Name>_BaseColor, <Name>_Normal, <Name>_ORM und <Name>_Tint.
	 * Bis die Texturen da sind, färbt DustColor aus der Tabelle eine weiße Fläche ein.
	 * false mit Log-Fehler, wenn sich ein Knoten nicht anlegen lässt.
	 */
	static bool Build(UMaterial& Material, const USLSurfaceTable& Table);
};
