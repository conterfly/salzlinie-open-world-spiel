// Grundtypen des Straßennetzes (Modul 011): Querprofil, Straße, Kreuzung.
//
// Es gilt Rechtsverkehr. Von der Mittellinie aus zählt der Abstand nach rechts positiv, in Richtung der Linie gesehen.
// Fahrspuren zählen von innen nach außen, erst alle in Richtung der Linie, dann die Gegenrichtung.

#pragma once

#include "CoreMinimal.h"

#include "SLRoadTypes.generated.h"

/** Die Reihenfolge ist der Rang an Kreuzungen ohne Ampel: Weiter oben hat Vorfahrt. */
UENUM(BlueprintType)
enum class ESLRoadKind : uint8
{
	/** Autobahn, 2 x 3 Spuren */
	Highway,
	/** Hauptstraße, 2 x 2 Spuren */
	Main,
	/** Nebenstraße, 2 x 1 Spur */
	Side,
	/** Gasse */
	Alley,
	/** Feldweg */
	Dirt
};

/** Wer eine Spur benutzen darf. Die Reihenfolge der Bits ist die der Tags in Config/DefaultPlugins.ini. */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ESLLaneUse : uint8
{
	None = 0 UMETA(Hidden),
	Car = 1 << 0,
	Truck = 1 << 1,
	Bus = 1 << 2,
	Bike = 1 << 3
};
ENUM_CLASS_FLAGS(ESLLaneUse);

/** Was neben der Fahrbahn gebaut wird. */
UENUM(BlueprintType)
enum class ESLRoadEdge : uint8
{
	/** Nichts, z. B. weil ein Baublock seinen Gehweg mitbringt. */
	Open,
	/** Bordstein und Gehweg */
	Sidewalk,
	/** Leitplanke */
	Rail
};

UENUM(BlueprintType)
enum class ESLSignal : uint8
{
	/** Keine Ampel, es gilt die Vorfahrt. */
	None,
	Red,
	Yellow,
	Green
};

/** Querschnitt und Regeln einer Straße. Kommt aus USLRoadType, die Berechnung kennt nur diese Zahlen. */
USTRUCT()
struct SLWORLD_API FSLRoadProfile
{
	GENERATED_BODY()

	/** Name des Lane Profile in Config/DefaultPlugins.ini, z. B. SL_Main. */
	UPROPERTY()
	FName ZoneProfile;

	UPROPERTY()
	ESLRoadKind Kind = ESLRoadKind::Side;

	/** Spuren je Richtung. */
	UPROPERTY()
	int32 LaneCount = 1;

	/** Alle Spuren führen in Richtung der Linie. */
	UPROPERTY()
	bool bOneWay = false;

	UPROPERTY()
	bool bHasMarkings = true;

	UPROPERTY()
	double LaneWidthCm = 325.0;

	/** Mittelstreifen zwischen den Richtungen. */
	UPROPERTY()
	double MedianWidthCm = 0.0;

	/** Parkstreifen je Seite. */
	UPROPERTY()
	double ParkingWidthCm = 0.0;

	/** Befestigter Rand je Seite. */
	UPROPERTY()
	double ShoulderWidthCm = 0.0;

	UPROPERTY()
	double SpeedKmh = 50.0;

	UPROPERTY()
	double MinRadiusCm = 0.0;

	/** Größte Längsneigung, 0,08 sind 8 %. */
	UPROPERTY()
	double MaxGrade01 = 0.08;

	/** Länge der Striche zwischen zwei Spuren und Abstand dazwischen. */
	UPROPERTY()
	double DashCm = 300.0;

	UPROPERTY()
	double DashGapCm = 600.0;

	/** Name des Belags in USLRoadSettings::Materials. */
	UPROPERTY()
	FName Surface;

	UPROPERTY()
	ESLLaneUse Uses = ESLLaneUse::Car;

	int32 GetTotalLaneCount() const { return bOneWay ? LaneCount : 2 * LaneCount; }

	/** true, wenn die Spur in Richtung der Linie führt. */
	bool IsForward(int32 Lane) const { return Lane < LaneCount; }

	/** Abstand der Spurmitte von der Mittellinie, nach rechts positiv. */
	double GetLaneOffsetCm(int32 Lane) const;

	/** Von der Mittellinie bis zum Rand der Fahrbahn. */
	double GetHalfWidthCm() const;

	/** Gleiche Spuren an gleicher Stelle: Zwei Straßen passen ohne Kreuzung aneinander. */
	bool Matches(const FSLRoadProfile& Other) const;
};

/** Ein Punkt der Mittellinie. Dazwischen liegt eine kubische Kurve wie bei USplineComponent. */
USTRUCT()
struct SLWORLD_API FSLRoadKnot
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Position = FVector::ZeroVector;

	/** Tangenten in cm, so lang wie der Weg bis zum Nachbarpunkt bei einer geraden Strecke. */
	UPROPERTY()
	FVector ArriveTangent = FVector::ZeroVector;

	UPROPERTY()
	FVector LeaveTangent = FVector::ZeroVector;
};

/** Eine Straße, wie sie das Netz kennt. Weltkoordinaten. */
USTRUCT()
struct SLWORLD_API FSLRoadRecord
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid Id;

	/** Für Meldungen. */
	UPROPERTY()
	FString Name;

	UPROPERTY()
	FSLRoadProfile Profile;

	UPROPERTY()
	TArray<FSLRoadKnot> Knots;

	/** Bauwerke neben der Fahrbahn, in Richtung der Linie. */
	UPROPERTY()
	ESLRoadEdge LeftEdge = ESLRoadEdge::Open;

	UPROPERTY()
	ESLRoadEdge RightEdge = ESLRoadEdge::Open;

	/** Ändert sich mit jedem Wert. Daran erkennen Straße und Netz, ob sie noch zusammenpassen. */
	uint32 GetKey() const;
};

/** Anschluss einer Kreuzung. */
USTRUCT()
struct SLWORLD_API FSLJunctionArm
{
	GENERATED_BODY()

	/** Richtung von der Mitte nach außen, Welt. 0 ist Osten (+X), 90 ist Süden (+Y). */
	UPROPERTY()
	double YawDeg = 0.0;

	UPROPERTY()
	FSLRoadProfile Profile;

	/** Einbahnstraße: true, wenn sie zur Kreuzung hin führt. */
	UPROPERTY()
	bool bInbound = false;

	/** Bordstein und Gehweg bis zum nächsten Arm im Uhrzeigersinn. */
	UPROPERTY()
	bool bSidewalk = false;

	FVector GetDirection() const;

	/** Zahl der Spuren zur Kreuzung hin. */
	int32 GetInLaneCount() const { return Profile.bOneWay && !bInbound ? 0 : Profile.LaneCount; }

	/** Zahl der Spuren von der Kreuzung weg. */
	int32 GetOutLaneCount() const { return Profile.bOneWay && bInbound ? 0 : Profile.LaneCount; }
};

/** Eine Kreuzung, wie sie das Netz kennt. Weltkoordinaten, immer waagerecht. */
USTRUCT()
struct SLWORLD_API FSLJunctionRecord
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid Id;

	UPROPERTY()
	FString Name;

	UPROPERTY()
	FVector Position = FVector::ZeroVector;

	/** Aufsteigend nach YawDeg, siehe SortArms. */
	UPROPERTY()
	TArray<FSLJunctionArm> Arms;

	UPROPERTY()
	bool bHasLights = false;

	/** Verschiebt das Ampelprogramm, z. B. für eine grüne Welle. */
	UPROPERTY()
	double OffsetSec = 0.0;

	/** Bringt die Winkel auf 0 bis 360 Grad und die Arme in diese Reihenfolge. */
	void SortArms();

	uint32 GetKey() const;
};

/** Maße und Zeiten, die für das ganze Netz gelten. Kommt aus USLRoadSettings. */
USTRUCT()
struct SLWORLD_API FSLRoadRules
{
	GENERATED_BODY()

	/** Radius der Bordsteine an Kreuzungen. */
	UPROPERTY()
	double CornerRadiusCm = 300.0;

	/** Kleinster Radius einer Spur beim Abbiegen. */
	UPROPERTY()
	double MinTurnRadiusCm = 800.0;

	/** Gerades Stück zwischen Ecke und Straße, darin liegen Fußgängerüberweg und Haltelinie. */
	UPROPERTY()
	double ThroatCm = 450.0;

	/** Abstand der Querreihen auf gerader Strecke. */
	UPROPERTY()
	double RowCm = 300.0;

	/** So weit darf eine Kurve von ihren Sehnen abweichen. */
	UPROPERTY()
	double ChordErrorCm = 1.0;

	/** Punkte einer Spur, die weniger als das neben der Geraden liegen, entfallen im Netz. */
	UPROPERTY()
	double LaneErrorCm = 1.0;

	/** So nah müssen zwei Enden liegen, damit sie verbunden sind. */
	UPROPERTY()
	double JoinCm = 5.0;

	UPROPERTY()
	double GreenSec = 25.0;

	UPROPERTY()
	double YellowSec = 3.0;

	UPROPERTY()
	double AllRedSec = 1.0;

	/** Zeitverlust an einer Ampel und beim Abbiegen, nur für die Wegsuche. */
	UPROPERTY()
	double LightDelaySec = 12.0;

	UPROPERTY()
	double TurnDelaySec = 4.0;

	/** Tempo auf der Kreuzung beim Abbiegen. */
	UPROPERTY()
	double TurnSpeedKmh = 25.0;
};
