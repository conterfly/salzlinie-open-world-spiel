// Baut die Graphen der 12 Mastermaterialien. Alle anderen Materialien des Spiels sind Instanzen davon.

#pragma once

#include "CoreMinimal.h"

class UMaterial;
class UMaterialFunction;
class UMaterialParameterCollection;
class USLSurfaceTable;
class UTexture;

/** Was die Mastermaterialien gemeinsam benutzen. */
struct FSLMaterialParts
{
	UMaterialParameterCollection& World;
	UMaterialFunction& Wetness;
	UMaterialFunction& Puddle;
	UMaterialFunction& Prints;
	UMaterialFunction& Dirt;
	UMaterialFunction& Triplanar;

	// Neutrale Texturen als Vorgabe
	UTexture& BaseColor;
	UTexture& Normal;
	UTexture& Orm;

	/** RT_GrassTracks: wo zuletzt jemand ins Gras getreten ist. */
	UTexture& Tracks;

	/** Farben der Bodenebenen von M_Landscape. */
	const USLSurfaceTable& Surfaces;
};

struct FSLMasterMaterials
{
	/** Obergrenze für das ganze Spiel (Modul 025). */
	static constexpr int32 MaxCount = 12;

	/** M_Opaque bis M_Hair. */
	static TArray<FString> GetNames();

	/** false mit Log-Fehler, wenn der Name unbekannt ist oder ein Knoten fehlt. */
	static bool Build(UMaterial& Material, const FString& Name, const FSLMaterialParts& Parts);
};
