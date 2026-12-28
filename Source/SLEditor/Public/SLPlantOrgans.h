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
	/** Stiel vor der Blattfläche. */
	double Stalk = 0.08;
	/** Breitenstufen, mehr ergibt einen runderen Rand. */
	int32 StepCount = 3;
	/** Wellen am Rand, als Anteil der Breite. */
	double Wave = 0.0;
};

struct SLEDITOR_API FSLPlantOrgans
{
	static FSLPlantOrgan MakeBlade(const FSLBladeForm& Form);

	/** Handförmiges Blatt mit fünf Lappen, wie bei Platane und Ahorn. */
	static FSLPlantOrgan MakeLobedLeaf(FSLPlantDice& Dice);

	/** Dickes, saftiges Blatt mit dreieckigem Querschnitt, wie bei der Mittagsblume. */
	static FSLPlantOrgan MakeSucculent(double Width, double CurlDeg);

	/** Kleeblatt aus drei Herzen auf einem Stiel, der nach oben zeigt. */
	static FSLPlantOrgan MakeTrefoil(FSLPlantDice& Dice);

	/** Büschel aus Nadeln, die nach vorn abstehen. ThicknessShare ist die Breite einer Nadel im Verhältnis zur Länge. */
	static FSLPlantOrgan MakeNeedles(FSLPlantDice& Dice, int32 NeedleCount, double ThicknessShare, double OpenDeg);

	/** Flacher Zweig aus Schuppenblättern, wie bei Zypresse und Tamariske. */
	static FSLPlantOrgan MakeSpray(FSLPlantDice& Dice, int32 SideCount, double ThicknessShare, double Flatness01);

	/** Blüte mit einzelnen Blütenblättern, die Mitte liegt im Ursprung, X zeigt aus der Blüte heraus. */
	static FSLPlantOrgan MakeFlower(FSLPlantDice& Dice, int32 PetalCount, double PetalWidth, double CupDeg, double CoreShare);

	/** Kolben oder Rispe aus vielen kleinen Blättchen rund um eine Achse. */
	static FSLPlantOrgan MakeSpike(FSLPlantDice& Dice, int32 PetalCount, double RadiusShare, double OpenDeg);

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
