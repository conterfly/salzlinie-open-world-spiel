// Macht aus Straßen und Kreuzungen Formen für ZoneGraph, das Spurnetz für viele Fahrzeuge (Mass).
//
// Lane Profiles stehen in Config/DefaultPlugins.ini und heißen wie die Straßentypen: SL_Main zu DA_RoadType_Main.
// Eine Spur über eine Kreuzung hat ein eigenes Profil mit genau einer Spur.

#pragma once

#include "CoreMinimal.h"
#include "SLRoadTypes.h"
#include "UObject/Object.h"

#include "SLLaneBuilder.generated.h"

class UZoneShapeComponent;

/** Eine Spur oder ein Streifen ohne Verkehr in einem Lane Profile. */
struct FSLZoneLane
{
	double WidthCm = 0.0;

	/** 1 in Richtung der Linie, -1 dagegen, 0 ohne Verkehr. */
	int32 Direction = 0;

	ESLLaneUse Uses = ESLLaneUse::None;
};

UCLASS()
class SLWORLD_API USLLaneBuilder : public UObject
{
	GENERATED_BODY()

public:
	/** Lane Profile der Spuren über Kreuzungen. */
	static const FName TurnProfile;

	/** Streifen eines Lane Profile, wie ZoneGraph sie zählt: von rechts nach links. */
	static TArray<FSLZoneLane> MakeZoneLanes(const FSLRoadProfile& Profile);

#if WITH_EDITOR
	/** Legt die Form auf eine Linie in Weltkoordinaten. false mit Log-Fehler, wenn es das Lane Profile nicht gibt. */
	static bool Write(UZoneShapeComponent& Shape, TConstArrayView<FVector> Line, FName ZoneProfile, const FSLRoadRules& Rules);

	/** Vergleicht das Lane Profile mit dem Querprofil der Straße. Leer, wenn beide dieselben Spuren an derselben Stelle haben. */
	static TArray<FString> FindProblems(const FSLRoadProfile& Profile);

	/** Wie Build > Build ZoneGraph: rechnet das Spurnetz der geöffneten Karte neu. */
	static void RequestRebuild();
#endif
};
