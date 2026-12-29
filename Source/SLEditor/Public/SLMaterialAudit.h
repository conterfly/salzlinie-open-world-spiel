// Prüft Materialien und Meshes nach den Regeln von Modul 025.
//
// Konsolenbefehl im Editor: sl.Material.Audit

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLMaterialAudit.generated.h"

class UMaterial;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class SLEDITOR_API USLMaterialAudit : public UObject
{
	GENERATED_BODY()

public:
	// Grundfarbe, linear
	static constexpr float MinColor = 0.02f;
	static constexpr float MaxColor = 0.90f;
	static constexpr float MinMetalColor = 0.50f;
	static constexpr float MaxMetalColor = 1.00f;

	// Texturdichte
	static constexpr double DensityPxPerM = 512.0;
	static constexpr double NearDensityPxPerM = 1024.0;
	static constexpr double DensityTolerance01 = 0.20;

	/** Dieser Anteil der Messungen muss in der Toleranz liegen. */
	static constexpr double MinDensityShare01 = 0.95;

	static constexpr int32 MaxPermutationCount = 1500;

	/** Größte und kleinste Grundfarbe eines Materials, getrennt nach Metall und dem Rest. */
	struct FColorRange
	{
		int32 SampleCount = 0;
		int32 OutsideCount = 0;
		float Min = 0.0f;
		float Max = 0.0f;
	};

	struct FDensity
	{
		FString Mesh;
		FString Material;
		double PxPerM = 0.0;
		bool bInRange = false;
	};

	/** Alle Materialien und Instanzen unter /Game/SL. */
	static TArray<UMaterialInterface*> LoadMaterials();

	/** true für Oberflächen und Decals. Wolken, Himmel, Regen, Lichtpunkte in der Ferne und Nachbearbeitung gibt es je einmal, sie zählen nicht zu den 12 Mastermaterialien. */
	static bool IsMaster(const UMaterial& Material);

	/** Alle Static Meshes unter /Game/SL. */
	static TArray<UStaticMesh*> LoadMeshes();

	/** Rechnet BaseColor mal Color an 4.096 Stellen je Texturpaar. SampleCount ist 0, wenn das Material keine solche Textur hat. */
	static FColorRange MeasureColor(UMaterialInterface& Material);

	/** Ein Eintrag je Materialplatz mit Textur. Bezug ist der nähere der beiden Zielwerte, bei Pflanzen gilt nur die untere Grenze. */
	static TArray<FDensity> MeasureDensity(TConstArrayView<UStaticMesh*> Meshes);

	/** Shader je Mastermaterial: Shader-Typen mal verschiedene Schalterstellungen aller Instanzen. 0, wenn keine Shader übersetzt sind. */
	static int32 CountPermutations(UMaterial& Master, TConstArrayView<UMaterialInterface*> Materials);

	/** Leere Materialplätze und Materialien der Engine. */
	static TArray<FString> FindPlaceholders(TConstArrayView<UStaticMesh*> Meshes);
};
