// Blätter, Nadeln, Blüten und Früchte als kleine Vorlagen. Eine Pflanze stempelt sie tausendfach, jedes Mal etwas anders gedreht und groß.

#pragma once

#include "CoreMinimal.h"
#include "SLPlantMesh.h"

struct FSLPlantDice;

/** Woraus ein Teil eines Organs besteht. Welches Material das ist, bestimmt die Pflanze. */
enum class ESLOrganPart : uint8
{
	Leaf,
	Wood,
	Flower,
	/** Mitte einer Blüte. */
	Core,
	Count
};

/** Vorlage in eigener Lage: X zeigt vom Stiel zur Spitze, Y zur Seite, Z ist die Oberseite. Länge 1. */
struct SLEDITOR_API FSLPlantOrgan
{
	struct FPoint
	{
		FVector3f Place = FVector3f::ZeroVector;
		FVector3f Normal = FVector3f::UpVector;
		FVector2f Uv = FVector2f::ZeroVector;
	};

	struct FTriangle
	{
		FIntVector Corners = FIntVector::ZeroValue;
		ESLOrganPart Part = ESLOrganPart::Leaf;
	};

	TArray<FPoint> Points;
	TArray<FTriangle> Triangles;

	/** Hängt eine andere Vorlage an, verschoben, gedreht und verkleinert. */
	void Append(const FSLPlantOrgan& Other, const FTransform& Place, ESLOrganPart Part);
	void Append(const FSLPlantOrgan& Other, const FTransform& Place);

	/** Rechnet weiche Normalen aus den Flächen. */
	void UpdateNormals();
};

/** Form eines einfachen Blatts. Längen als Anteil der Blattlänge. */
struct FSLBladeForm
{
	double Width = 0.4;
	/** Stelle der größten Breite, unter 0,5 eiförmig, darüber verkehrt eiförmig. */
	double Belly01 = 0.45;
	/** 1 = rund, 2 = spitz. */
	double TipPower = 1.3;
	/** Winkel, um den die Hälften an der Mittelrippe hochstehen. */
	double FoldDeg = 14.0;
	/** So weit biegt sich das Blatt bis zur Spitze nach unten. */
	double CurlDeg = 25.0;
	/** Stufen sitzen zur Spitze hin dichter, damit ein breites rundes Ende auch rund aussieht. */
	bool bRoundTip = false;
	/** Stiel vor der Blattfläche. */
	double Stalk = 0.08;
	/** Breitenstufen, mehr ergibt einen runderen Rand. */
	int32 StepCount = 3;
	/** Wellen am Rand, als Anteil der Breite. */
	double Wave = 0.0;
};

/** Festes, dickes Blatt von Agave und Yucca. Längen als Anteil der Blattlänge. */
struct FSLSwordForm
{
	double Width = 0.17;
	/** Größte Dicke im Verhältnis zur Breite. */
	double Thickness = 0.28;
	/** Breite am Blattgrund im Verhältnis zur größten. */
	double Base01 = 0.7;
	/** Stelle der größten Breite. */
	double Belly01 = 0.42;
	/** So weit biegt sich das Blatt bis zur Spitze nach unten, mit Minus nach oben. */
	double CurlDeg = -12.0;
	/** Enddorn. */
	double Spine = 0.05;
	int32 StepCount = 12;
	/** Zähne je Rand, ihre Länge gehört zur Blattlänge. */
	int32 ToothCount = 0;
	double Tooth = 0.018;
};

struct SLEDITOR_API FSLPlantOrgans
{
	static FSLPlantOrgan MakeBlade(const FSLBladeForm& Form);

	/** Dasselbe Blatt aus vier Flächen, für hohe Kronen, an die niemand nah herankommt. */
	static FSLPlantOrgan MakeFarBlade(const FSLBladeForm& Form);

	/** Handförmiges Blatt mit fünf Lappen, wie bei Platane und Ahorn. bFar: nur Spitzen und Buchten der Lappen. */
	static FSLPlantOrgan MakeLobedLeaf(FSLPlantDice& Dice, bool bFar);

	/** Dickes, saftiges Blatt mit dreieckigem Querschnitt, wie bei der Mittagsblume. */
	static FSLPlantOrgan MakeSucculent(double Width, double CurlDeg);

	/** Agavenblatt: oben eine Rinne, unten rund, Zähne am Rand und ein Enddorn. Zähne und Dorn gehören zum Teil Core. */
	static FSLPlantOrgan MakeSword(FSLPlantDice& Dice, const FSLSwordForm& Form);

	/** Kleeblatt aus drei Herzen auf einem Stiel, der nach oben zeigt. */
	static FSLPlantOrgan MakeTrefoil(FSLPlantDice& Dice);

	/** Büschel aus Nadeln, die nach vorn abstehen. ThicknessShare ist die Breite einer Nadel im Verhältnis zur Länge. */
	static FSLPlantOrgan MakeNeedles(FSLPlantDice& Dice, int32 NeedleCount, double ThicknessShare, double OpenDeg);

	/** Flacher Zweig aus Schuppenblättern, wie bei Zypresse und Wacholder. bForks: Lange Seitentriebe teilen sich noch einmal. */
	static FSLPlantOrgan MakeSpray(FSLPlantDice& Dice, int32 SideCount, double ThicknessShare, double Flatness01, bool bForks);

	/** Blüte mit einzelnen Blütenblättern, die Mitte liegt im Ursprung, X zeigt aus der Blüte heraus. StepCount wie bei FSLBladeForm, 0 für hohe Kronen. */
	static FSLPlantOrgan MakeFlower(FSLPlantDice& Dice, int32 PetalCount, double PetalWidth, double CupDeg, double CoreShare, int32 StepCount);

	/** Große Blüte aus der Nähe: Die Blütenblätter sind Fächer mit welligem Rand, in der Mitte stehen Staubfäden. ColumnLength ist die Säule des Hibiskus, 0 ohne. */
	static FSLPlantOrgan MakeBlossom(FSLPlantDice& Dice, int32 PetalCount, double PetalWidth, double CupDeg, double CoreShare, double ColumnLength);

	/** Kugel aus vielen kleinen Blüten wie beim Klee. Die untersten hängen. */
	static FSLPlantOrgan MakeHead(FSLPlantDice& Dice, int32 PetalCount);

	/** Ähre oder Rispe aus vielen kleinen Blättchen rund um eine Achse. GrainWidth ist ihre Breite im Verhältnis zur Länge. */
	static FSLPlantOrgan MakeSpike(FSLPlantDice& Dice, int32 PetalCount, double RadiusShare, double OpenDeg, double GrainWidth);

	/** Lockere Rispe eines Grases: feine Ästchen mit je einem Korn. Beide Längen im Verhältnis zur ganzen Rispe. */
	static FSLPlantOrgan MakePanicle(FSLPlantDice& Dice, int32 GrainCount, double GrainLength, double Reach);

	/** Glatter Kolben des Rohrkolbens, darüber die dünne Spitze. */
	static FSLPlantOrgan MakeCob();

	/** Kugel, Olive oder Dattel. Radius im Verhältnis zur Länge. */
	static FSLPlantOrgan MakeFruit(double RadiusShare, int32 SideCount);

	/** Kiefernzapfen mit Schuppen. */
	static FSLPlantOrgan MakeCone(FSLPlantDice& Dice);
};

/** Wo und wie ein Organ in der Pflanze sitzt. */
struct FSLOrganPlace
{
	FVector Stalk = FVector::ZeroVector;
	/** Vom Stiel zur Spitze. */
	FVector Direction = FVector::ForwardVector;
	/** Oberseite. Muss nicht genau senkrecht auf Direction stehen. */
	FVector Up = FVector::UpVector;
	double LengthCm = 5.0;
	int32 Limb = 0;
	/** Wind an der Stelle, an der es hängt. Zur Spitze hin kommt das Flattern dazu. */
	FColor Motion = FColor(0, 0, 0, 0);
	double Flutter01 = 1.0;
	double Tone01 = 0.5;
	/** Weg von der Mitte der Krone, Länge 1. Die Normale neigt sich um Round01 dorthin, dann wirkt die Krone rund statt zerhackt. */
	FVector Outward = FVector::UpVector;
	double Round01 = 0.0;
};

/** Material je Teil als Stelle in FSLPlantMesh::Slots. */
struct FSLOrganSlots
{
	int32 Slots[static_cast<int32>(ESLOrganPart::Count)] = {};
};

struct SLEDITOR_API FSLOrganStamp
{
	static void Add(FSLPlantMesh& Mesh, const FSLPlantOrgan& Organ, const FSLOrganPlace& Place, const FSLOrganSlots& Slots);
};
