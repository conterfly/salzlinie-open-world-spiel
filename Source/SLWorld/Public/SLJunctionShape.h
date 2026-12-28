// Form einer Kreuzung: Ecken, Anschlusspunkte und Abbiegespuren. Reine Logik ohne Actor.
//
// Von innen nach außen hat jeder Arm drei Abschnitte: Mitte bis CornerCm (offene Fläche mit runden Ecken),
// CornerCm bis SocketCm (gerades Stück mit Überweg und Haltelinie), dahinter beginnt die Straße.

#pragma once

#include "CoreMinimal.h"
#include "SLRoadTypes.h"

/** Richtung beim Überqueren, von der Einfahrt aus gesehen. */
enum class ESLTurn : uint8
{
	Straight,
	Left,
	Right
};

/** Eine Spur über die Kreuzung. */
struct FSLJunctionLane
{
	int32 FromArm = INDEX_NONE;
	int32 ToArm = INDEX_NONE;

	/** Spuren von innen nach außen. */
	int32 FromLane = 0;
	int32 ToLane = 0;

	ESLTurn Turn = ESLTurn::Straight;

	/** Von Anschluss zu Anschluss, Welt. */
	TArray<FVector> Points;

	/** Kleinster Radius auf der Spur. */
	double RadiusCm = 0.0;

	/** Stellen in FSLJunctionShape::Lanes, denen diese Spur Vorfahrt gibt. Mit Ampel nur innerhalb derselben Phase. */
	TArray<int32> Yields;
};

struct SLWORLD_API FSLJunctionShape
{
	// Überweg und Haltelinie im geraden Stück, vom Ende der Ecke nach außen. Zusammen 410 cm, das passt in FSLRoadRules::ThroatCm.
	static constexpr double CrosswalkStartCm = 20.0;
	static constexpr double CrosswalkEndCm = 320.0;
	static constexpr double StopStartCm = 370.0;
	static constexpr double StopEndCm = 410.0;

	struct FArm
	{
		FVector Direction;

		/** Beim Blick nach außen. */
		FVector Right;

		double CornerCm = 0.0;
		double SocketCm = 0.0;

		/** Nummer der Ampelphase. Gegenüberliegende Arme haben dieselbe. */
		int32 Phase = 0;
	};

	/** false mit Grund, wenn zwei Arme zu dicht liegen oder es zu wenige sind. */
	bool Make(const FSLJunctionRecord& Record, const FSLRoadRules& Rules, FString& OutProblem);

	FVector GetSocket(int32 Arm) const { return Center + Arms[Arm].Direction * Arms[Arm].SocketCm; }

	/** Bordstein von der rechten Kante eines Arms zur linken des nächsten, Welt, beide Enden bei CornerCm. */
	TArray<FVector> GetCorner(int32 Arm) const;

	/** Fuß der Ampel: rechts neben den wartenden Autos hinter dem Überweg, damit man sie von der Haltelinie aus sieht. */
	FVector GetLightPlace(int32 Arm) const;

	/** Ampel eines Arms zu einer Zeit. */
	ESLSignal GetSignal(int32 Arm, double TimeSec) const;

	/** Dauer eines ganzen Ampelprogramms. */
	static double GetCycleSec(int32 InPhaseCount, const FSLRoadRules& Rules) { return InPhaseCount * (Rules.GreenSec + Rules.YellowSec + Rules.AllRedSec); }

	/** Dasselbe wie die andere Fassung, aus wenigen Zahlen. So merkt sich das Netz die Ampeln. */
	static ESLSignal GetSignal(int32 Phase, int32 InPhaseCount, double TimeSec, const FSLRoadRules& Rules);

	/** Zeit bis zum nächsten Wechsel irgendeiner Phase. Alle Phasen sind gleich lang, deshalb reicht die Zeit. */
	static double GetTimeToChangeSec(double TimeSec, const FSLRoadRules& Rules);

	/** Arme, die sich gegenüberliegen, bekommen dieselbe Phase. Liefert die Zahl der Phasen. */
	static int32 AssignPhases(TConstArrayView<FSLJunctionArm> SourceArms, TArray<int32>& OutPhases);

	/** Ab diesem Knick ist es Abbiegen. */
	static ESLTurn GetTurn(double FromYawDeg, double ToYawDeg);

	FVector Center = FVector::ZeroVector;
	TArray<FArm> Arms;
	TArray<FSLJunctionLane> Lanes;
	int32 PhaseCount = 0;

private:
	void MakeDistances();
	void AddLanes(int32 From, int32 To);
	void AddLane(int32 From, int32 To, int32 FromLane, int32 ToLane, ESLTurn Turn);
	void EnsureExits(int32 From);
	void MakeYields();

	/** true, wenn B vor A fährt. */
	bool HasPriority(const FSLJunctionLane& B, const FSLJunctionLane& A) const;

	FSLJunctionRecord Source;
	FSLRoadRules SourceRules;
};
