// Verteilt Pflanzen auf einer Fläche. Reine Logik ohne PCG und ohne Karte, deshalb darf jeder Thread rechnen und jeder Test prüfen.
//
// Jede Schicht hat ein festes Raster über der ganzen Karte mit höchstens einer Pflanze je Zelle. So passen Kartenstücke
// nahtlos aneinander, zwei Bäume stehen nie ineinander und eine neu geladene Wiese sieht aus wie vorher.
//
// Welche Art überwiegt, wie dicht und wie hoch es wächst, wechselt von Fleck zu Fleck. Keine Wiese gleicht der anderen.

#pragma once

#include "CoreMinimal.h"
#include "Containers/StaticArray.h"
#include "SLPlantTypes.h"
#include "Templates/Function.h"

class FSLPlantClearings;
struct FSLPlantDice;

class SLWORLD_API FSLPlantScatter
{
public:
	/** Boden an einer Stelle, false ohne Gelände. Dicke Bäume fragen bis zu GetReachCm außerhalb der Fläche nach. */
	using FGroundSource = TFunctionRef<bool(const FVector2D& Place, FSLPlantGround& OutGround)>;

	FSLPlantScatter(TArray<FSLPlantSpecies>&& InSpecies, const FSLPlantRules& InRules);

	/** Alle Pflanzen einer Schicht in Area. Der obere Rand gehört schon zum nächsten Stück. */
	TArray<FSLPlantSpot> Scatter(const FBox2D& Area, ESLPlantLayer Layer, const FSLPlantClearings& Clearings, FGroundSource Ground) const;

	/** Straßenbäume in gleichem Abstand, nur Plätze innerhalb von Area. */
	TArray<FSLPlantSpot> ScatterStreets(const FBox2D& Area, TConstArrayView<FSLPlantCurb> Curbs) const;

	/** 1 mitten im Wald, 0 auf der Wiese, dazwischen am Waldrand. */
	double GetForest01(const FVector2D& Place) const;

	/** 0 = trocken, 1 = nass. Sand trocknet aus. */
	double GetMoisture01(const FVector2D& Place, double Sand01) const;

	const TArray<FSLPlantSpecies>& GetSpecies() const { return Species; }
	const FSLPlantRules& GetRules() const { return Rules; }

	/** Kantenlänge einer Zelle, 0 wenn in dieser Schicht nichts wächst. */
	double GetCellCm(ESLPlantLayer Layer) const { return Layers[static_cast<int32>(Layer)].CellCm; }

	/** So weit vor dem Rand einer Fläche liest Scatter noch den Boden. 0, wenn es nur dünne Pflanzen gibt. */
	double GetReachCm(ESLPlantLayer Layer) const;

private:
	/** Anteil der Zellen, in denen etwas steht. */
	struct FChance
	{
		double Forest = 0.0;
		double Meadow = 0.0;
	};

	struct FLayer
	{
		double CellCm = 0.0;
		TStaticArray<FChance, static_cast<int32>(ESLPlantClimate::Count)> Climates;
		/** Größte Werte aus Climates, für die schnelle Absage ohne Blick auf den Boden. */
		FChance Most;
		double ThickestTrunkCm = 0.0;
		TArray<int32> Species;
	};

	/** Wählt nach Häufigkeit unter den Arten, denen der Platz gefällt. INDEX_NONE, wenn keine passt. */
	int32 Choose(const FLayer& Layer, bool bForest, const FVector2D& Place, const FSLPlantGround& Ground, double Chance) const;

	/** So weit darf eine Pflanze in ihrer Zelle wandern, als Anteil der Zelle. Dicke Stämme bleiben in der Mitte. */
	static double GetJitter01(double CellCm, double TrunkCm);

	/** Flecken von 0 bis 1, deren Enden so häufig sind wie ihre Mitte. */
	static double GetSpread01(const FVector2D& Place, double PatchCm, uint32 Salt);

	static bool Likes(const FSLPlantSpecies& Kind, const FSLPlantGround& Ground, double Moisture01);

	TArray<FSLPlantSpecies> Species;
	FSLPlantRules Rules;
	TStaticArray<FLayer, static_cast<int32>(ESLPlantLayer::Count)> Layers;
	double ForestLevel = 0.0;
};
