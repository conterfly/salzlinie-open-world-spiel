// Wo an einer Straße Laternen stehen. Reine Rechnung ohne Actor.

#pragma once

#include "CoreMinimal.h"

class FSLRoadGraph;
struct FSLPlantCurb;
struct FSLPlantRules;
struct FSLRoadPath;
struct FSLRoadProfile;

/** Fuß eines Masts, +X zeigt zur Fahrbahn. */
struct FSLLampPlace
{
	FTransform Foot;

	/** Natriumdampf statt LED. */
	bool bSodium = false;
};

struct SLEDITOR_API FSLLampPlan
{
	/**
	 * Autobahn: beide Seiten gegenüber. Hauptstraße: beide Seiten versetzt. Nebenstraße und Gasse: nur rechts. Feldweg: keine.
	 * In der Stadt steht an jeder Einmündung eine Laterne.
	 * SpacingCm ist der größte Abstand auf einer Seite, EdgeCm der vom Rand der Fahrbahn zum Mast.
	 */
	static TArray<FSLLampPlace> AlongRoad(const FSLRoadPath& Path, const FSLRoadProfile& Profile, double SpacingCm, double EdgeCm);

	/**
	 * Rückt Masten an Bordsteinen in die Mitte zwischen zwei Straßenbäume. So fällt kein Baum weg,
	 * und keine Krone hüllt die Leuchte ein. Wer schon 5 m Platz hat, bleibt stehen. Gemeint sind Masten, die weiter auseinander stehen als die Bäume.
	 */
	static void MoveBetweenTrees(TArray<FSLLampPlace>& Places, TConstArrayView<FSLPlantCurb> Curbs, const FSLPlantRules& Rules);

	/** Entfernt Masten, die auf einer Fahrspur stünden, z. B. an spitzen Einmündungen. */
	static void ClearLanes(TArray<FSLLampPlace>& Places, const FSLRoadGraph& Graph, double EdgeCm);

	/** Rund um einen Baublock, der seine Straße selbst mitbringt (FSLStreetDims). Center ist die Mitte des Blocks. */
	static TArray<FSLLampPlace> AroundBlock(const FTransform& Center, double SpacingCm, double EdgeCm);
};
