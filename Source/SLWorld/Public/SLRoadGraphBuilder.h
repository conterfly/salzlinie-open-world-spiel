// Verbindet Straßen und Kreuzungen zum Netz. Reine Logik ohne Actor, dieselben Eingaben ergeben immer dasselbe Netz.

#pragma once

#include "CoreMinimal.h"
#include "SLRoadGraphData.h"
#include "SLRoadTypes.h"

/** Eine Stelle, an der eine Straße anschließen kann: Arm einer Kreuzung oder Ende einer anderen Straße. */
struct FSLRoadSocket
{
	FVector Position = FVector::ZeroVector;

	/** Von der Kreuzung oder Straße weg, waagerecht. */
	FVector Outward = FVector::ForwardVector;

	FSLRoadProfile Profile;

	/** Kreuzung oder Straße, zu der die Stelle gehört. */
	FGuid OwnerId;

	/** Arm der Kreuzung. Bei Straßen 0 für den Anfang und 1 für das Ende. */
	int32 Slot = 0;

	bool bIsJunction = false;

	/** Verkehr fährt hier zum Besitzer hinein. */
	bool bReceives = true;

	/** Verkehr kommt hier vom Besitzer heraus. */
	bool bSends = true;
};

struct SLWORLD_API FSLRoadGraphBuilder
{
	/** Baut das ganze Netz neu. Fehler stehen in OutProblems, der Rest des Netzes funktioniert trotzdem. */
	static FSLRoadGraphData Build(TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions, const FSLRoadRules& Rules, TArray<FString>& OutProblems);

	/** Alle Anschlüsse, auch die schon benutzten. */
	static TArray<FSLRoadSocket> FindSockets(TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions, const FSLRoadRules& Rules);

	/** true, wenn beide Stellen aneinanderliegen, zueinander zeigen und dieselben Spuren in derselben Richtung haben. */
	static bool Fits(const FSLRoadSocket& A, const FSLRoadSocket& B, const FSLRoadRules& Rules);

	/** Wie Fits, aber ohne Ort und Winkel: So eine Straße darf hier einrasten. */
	static bool HasSameLanes(const FSLRoadSocket& A, const FSLRoadSocket& B);

	/** Anfang oder Ende einer Straße mit mindestens zwei Punkten. */
	static FSLRoadSocket MakeRoadSocket(const FSLRoadRecord& Road, bool bIsEnd);

	/** Entfernt Punkte, die höchstens ErrorCm neben der Geraden liegen. */
	static TArray<FVector> Simplify(const TArray<FVector>& Points, double ErrorCm);
};
