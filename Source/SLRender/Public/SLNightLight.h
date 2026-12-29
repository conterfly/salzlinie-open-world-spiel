// Was alle Lichter am Stromnetz gemeinsam haben (Modul 027).

#pragma once

#include "CoreMinimal.h"

class USLLampComponent;
class USLLightDef;

/** Stand der Welt für ein Licht. Die Zeiten zählen in Sekunden, nicht in Spielzeit. */
struct FSLLightWorld
{
	/** „Schon immer so“: Nach dem Laden oder einem Zeitsprung brennt sofort alles, was brennen soll. */
	static constexpr double LongAgoSec = 1.0e6;

	/** Uhrzeit, 0 bis 24. */
	double Hour = 12.0;

	/** Spieltag. Wechselt mittags, damit eine Nacht ganz bleibt. */
	int32 Night = 0;

	/** true, sobald es für die Laternen dunkel genug ist. */
	bool bDark = false;

	/** Seit wann das so ist. */
	double DarkSec = LongAgoSec;

	bool bPowered = true;

	/** Seit wann der Strom da ist oder fehlt. */
	double PowerSec = LongAgoSec;
};

/** Laterne, Schild oder die Fenster eines Hauses. Meldet sich bei USLNightLightSubsystem an. */
class ISLNightLight
{
public:
	virtual ~ISLNightLight() = default;

	/** Bestimmt das Viertel im Stromnetz. */
	virtual FVector GetLightPlace() const = 0;

	/** Zeigt den Stand. Liefert die Sekunden, nach denen sich ohne neues Ereignis wieder etwas ändert. */
	virtual double ShowWorld(const FSLLightWorld& World) = 0;

	/** nullptr, wenn es keine einzelne Lampe ist. */
	virtual const USLLampComponent* AsLamp() const { return nullptr; }
};

/** Helligkeit einer Lampe und wann man wieder fragen muss. */
struct FSLLampLevel
{
	double Level01 = 0.0;
	double NextSec = 0.0;
};

/** Schaltverhalten von Lampen und Fenstern. Reine Rechnung ohne Actor. */
struct SLRENDER_API FSLLampSwitch
{
	/** So lange fällt eine Lampe bei Stromausfall ab. */
	static constexpr double PowerFadeSec = 0.15;

	/** Seed ist je Lampe fest: Dieselbe Laterne geht jeden Abend gleich früh an. SpreadSec verteilt alle auf diese Zeit. */
	static FSLLampLevel GetLamp(const USLLightDef& Def, const FSLLightWorld& World, uint32 Seed, double SpreadSec);

	/** Wann eine Lampe beim Einschalten an der Reihe ist, 0 = als Erste. */
	static double GetDelay01(uint32 Seed);

	/** Ist es eine der kaputten Lampen, die flackern? */
	static bool IsFlickering(const USLLightDef& Def, uint32 Seed);

	/** Fester Zufallswert 0 bis 1 für eine Lampe. Salt trennt verschiedene Fragen an dieselbe Lampe. */
	static double GetRandom01(uint32 Seed, uint32 Salt);

	/** Startwert aus dem Ort, damit er nach dem Nachladen einer Zelle derselbe ist. */
	static uint32 MakeSeed(const FVector& Place);

	/** Verschiebt die Reihenfolge der Zimmer: Jede Nacht sind andere Leute wach. */
	static double GetRoomShift01(int32 Night);

	/** Brennt in diesem Zimmer Licht? Rechnet wie der Shader (SLMaterialCode::RoomLight). RoomSeed kommt aus FSLPlacedPart. */
	static bool IsRoomLit(double RoomSeed, double LitShare01, double RoomShift01);
};
