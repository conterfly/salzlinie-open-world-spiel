// Höhen und Oberflächen eines Geländes als Raster, dazu die Vorgaben, die sie erfüllen müssen.

#pragma once

#include "CoreMinimal.h"

/** Standardwerte sind die Vorgaben aus Modul 009. Größere Karten übergeben eigene. */
struct SLEDITOR_API FSLTerrainSpec
{
	/** Komponenten je Seite, jede mit QuadsPerComponent Feldern. */
	int32 ComponentCount = 8;
	int32 QuadsPerComponent = 63;

	/** Abstand der Rasterpunkte. */
	double SpacingCm = 100.0;

	/** Maßstab der Höhe. 100 ergibt 0,78 cm je Stufe und Höhen von -256 bis +256 m. */
	double HeightScale = 100.0;

	/** Quadrat in der Mitte des Geländes. */
	double BuildZoneSizeM = 300.0;
	double MaxBuildZoneSlopePct = 2.0;
	double MaxHeightM = 25.0;

	/** Rasterpunkte je Seite, 505 im Prototyp. */
	int32 GetVertexCount() const { return ComponentCount * QuadsPerComponent + 1; }

	/** Höhe zu einem Wert der 16-Bit-Karte, 32768 ist 0. */
	double GetHeightCm(uint16 Value) const { return (static_cast<double>(Value) - 32768.0) / 128.0 * HeightScale; }
};

struct SLEDITOR_API FSLTerrainMaps
{
	/** Grauwert der Oberflächenkarte = (Stelle in FSLSurfaceTypes + 1) x Schritt, damit das Bild auch für Menschen lesbar ist. */
	static constexpr int32 SurfaceGrayStep = 30;

	/** Spalte = X, Zeile = Y, der erste Punkt hat das kleinste X und Y. Je Seite FSLTerrainSpec::GetVertexCount Punkte. */
	TArray<uint16> Heights;

	/** Stelle in FSLSurfaceTypes je Punkt. */
	TArray<uint8> Surfaces;

	/** Liest zwei PNG-Dateien: Höhen in 16 Bit Grau, Oberflächen in 8 Bit Grau. false mit Grund bei falschem Format oder falscher Größe. */
	bool Load(const FString& HeightFile, const FString& SurfaceFile, const FSLTerrainSpec& Spec, FString& OutProblem);

	/** Leer, wenn Bauzone, Höhen und Oberflächen die Vorgaben erfüllen. */
	TArray<FString> FindProblems(const FSLTerrainSpec& Spec) const;
};
