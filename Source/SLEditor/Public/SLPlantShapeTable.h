// Bauplan der Pflanzen. Gefüllt aus SourceData/015_Vegetation, wird nicht gespeichert.
// EditAnywhere ist nötig, weil der CSV-Import nur solche Felder füllt.

#pragma once

#include "CoreMinimal.h"
#include "SLTreeGrowth.h"
#include "UObject/Object.h"

#include "SLPlantShapeTable.generated.h"

class USLTextureSetTable;
struct FSLTextureSetRow;

UENUM()
enum class ESLPlantForm : uint8
{
	/** Holz, das Jahr für Jahr wächst: Bäume, Büsche und kriechende Zwergsträucher. */
	Woody,
	/** Stamm ohne Äste, oben ein Schopf aus Wedeln. */
	Palm,
	/** Gerippte Säule, auch mit Armen. */
	Cactus,
	/** Flache Glieder, eins wächst aus dem anderen, wie beim Feigenkaktus. */
	Pads,
	/** Büschel aus Halmen. */
	Grass,
	/** Blätter und Blüten auf eigenen Stielen aus einer Mitte. */
	Rosette
};

UENUM()
enum class ESLLeafForm : uint8
{
	/** Einfaches Blatt mit Mittelrippe. */
	Blade,
	/** Handförmig mit fünf Lappen. */
	Lobed,
	/** Büschel aus Nadeln. */
	Needles,
	/** Schuppen an flachen Zweigen. */
	Spray,
	/** Dick und dreikantig. */
	Succulent,
	/** Dreizählig wie Klee. */
	Trefoil,
	/** Gefiedert: Mohn, Farn und Palmwedel. */
	Feather,
	/** Fächer mit vielen Strahlen. */
	Fan,
	/** Steif und spitz, dicht um das Ende eines Asts, wie bei Yucca und Agave. */
	Dagger
};

UENUM()
enum class ESLFlowerForm : uint8
{
	None,
	/** Blütenblätter um eine Mitte. */
	Petals,
	/** Ähre aus vielen kleinen Blüten. */
	Spike,
	/** Lockere Rispe mit hängenden Ährchen. */
	Panicle,
	/** Weiche Fahne. */
	Plume,
	/** Runde oder längliche Frucht. */
	Fruit,
	/** Kiefernzapfen. */
	Cone,
	/** Glatter Kolben mit dünner Spitze wie beim Rohrkolben. */
	Cob,
	/** Kugel aus vielen kleinen Blüten wie beim Klee. */
	Head
};

/** Eine Pflanze. Die Meshes heißen SM_Veg_<Name>_01 und so weiter, jedes ist einzeln gewachsen. */
USTRUCT()
struct SLEDITOR_API FSLPlantShapeRow
{
	GENERATED_BODY()

	/** Zahl der einzeln gewachsenen Exemplare. */
	int32 GetVariantCount() const { return OpenCount + ForestCount + StreetCount; }

	/** Erst die frei stehenden, dann die aus dem Wald, dann die von der Straße. */
	ESLPlantHabit GetHabit(int32 Variant) const;

	bool IsTree() const { return TrunkCm >= MinTreeTrunkCm; }

	/** Mesh-Name eines Exemplars ohne Vorsilbe, z. B. HolmOak_03. */
	FString GetVariantName(int32 Variant) const { return FString::Printf(TEXT("%s_%02d"), *Name.ToString(), Variant + 1); }

	/** Dünnere Stämme haben nur Büsche. */
	static constexpr float MinTreeTrunkCm = 10.0f;

	/** Zweiter Teil der ID in SLVegetationDef.csv. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Name;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	ESLPlantForm Form = ESLPlantForm::Woody;

	/** Exemplare, die frei aufgewachsen sind. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "32"))
	int32 OpenCount = 1;

	/** Exemplare aus dem Wald: schlanker, mit hoher Krone. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "32"))
	int32 ForestCount = 0;

	/** Exemplare für die Straße, unten aufgeastet. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "32"))
	int32 StreetCount = 0;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.02", ClampMax = "90"))
	float HeightM = 1.0f;

	/** So weit weicht ein Exemplar von HeightM ab, als Anteil. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "0.4"))
	float HeightSpread01 = 0.1f;

	/** Dicke in Brusthöhe, bei Büschen die eines Triebs am Boden. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "300"))
	float TrunkCm = 0.0f;

	/** Durchmesser von Krone, Busch oder Büschel, wenn die Pflanze frei steht. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.05", ClampMax = "40"))
	float WidthM = 1.0f;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FSLGrowthRules Growth;

	/** Der Stamm wird am Boden um diesen Faktor breiter. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "2"))
	float RootFlareFactor = 0.0f;

	/** Tiefe der Wülste und Furchen im Stamm, als Anteil am Radius. Hoch bei alten Ölbäumen. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "0.6"))
	float FluteShare01 = 0.0f;

	/** Abgebrochene tote Äste unter der Krone. Bei Palmen trockene Wedel, die am Stamm hängen. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "60"))
	int32 StubCount = 0;

	/** Stelzwurzeln, die den Stamm über dem Boden halten. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "60"))
	int32 StiltCount = 0;

	/** Glatter grüner Schaft zwischen Stamm und Wedeln, wie bei der Königspalme. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "300"))
	float ShaftCm = 0.0f;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	ESLLeafForm LeafForm = ESLLeafForm::Blade;

	/** Blätter, Nadelbüschel oder Halme insgesamt. Bei Palmen Wedel. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "1", ClampMax = "60000"))
	int32 LeafCount = 1;

	/** Blätter je Zweig. Bei Palmen Fiedern je Wedel. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "1", ClampMax = "300"))
	int32 TwigLeafCount = 6;

	/** Blätter an derselben Stelle: 1 wechselständig, 2 gegenständig, 3 im Quirl. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "1", ClampMax = "4"))
	int32 KnotLeafCount = 1;

	/** Drehung von Knoten zu Knoten: 137,5 schraubig, 180 zweizeilig, 90 über Kreuz. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "180"))
	float KnotTwistDeg = 137.5f;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "500"))
	float TwigCm = 15.0f;

	/** Länge eines Blatts samt Stiel. Halme sind so lang wie die Pflanze hoch ist. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.3", ClampMax = "500"))
	float LeafCm = 10.0f;

	/** Breite im Verhältnis zur Länge. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.002", ClampMax = "1.5"))
	float LeafWidthFactor = 0.4f;

	/** Winkel zwischen Zweig und Blatt. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "120"))
	float LeafOpenDeg = 50.0f;

	/** So weit hängt ein Blatt. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "-60", ClampMax = "90"))
	float LeafSagDeg = 10.0f;

	/** 0 = Blätter liegen waagerecht zum Licht, 1 = sie stehen in alle Richtungen. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "1"))
	float LeafMess01 = 0.3f;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	ESLFlowerForm FlowerForm = ESLFlowerForm::None;

	/** Anteil der Zweige oder Stiele mit Blüte oder Frucht. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "1"))
	float FlowerShare01 = 0.0f;

	/** Blüten oder Früchte zusammen an einem Zweig. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "1", ClampMax = "200"))
	int32 FlowerCount = 1;

	/** Blütenblätter je Blüte oder Blüten je Kolben. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "3", ClampMax = "120"))
	int32 PetalCount = 5;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "200"))
	float FlowerCm = 0.0f;

	/** Früchte hängen, Blüten stehen. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	bool bFlowersHang = false;

	/** Zeile in SLPlantLooks.csv, leer ohne Holz. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Wood;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Leaf;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Flower;

	/** Mitte der Blüte, Haut der Frucht oder trockene Palmwedel. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Core;
};

/** Material MI_Veg_<Name>, eine Instanz von M_Foliage. */
USTRUCT()
struct FSLPlantLookRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Name;

	/** Ein Name aus SLTextureSets.csv. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName TextureSet;

	/** Kantenlänge der Textur in der Welt. Mit 2.048 px ergeben 2 m 1.024 px/m. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.1", ClampMax = "20"))
	float TextureSizeM = 1.0f;

	/** Jeder Kanal zwischen 45 und 240, das ist der erlaubte Bereich für Grundfarben. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FLinearColor Color = FLinearColor::White;

	/** Zweiter Ton. Jedes Blatt liegt irgendwo dazwischen, jede Pflanze hat dazu ihren eigenen Einschlag. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FLinearColor SecondColor = FLinearColor::White;

	/** Licht, das von hinten durch das Blatt scheint. Holz ist fast schwarz. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FLinearColor LeafLight = FLinearColor::Black;

	/** Farbe nach langer Dürre. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FLinearColor DryColor = FLinearColor::White;

	/** So viel davon nimmt die Pflanze in der schlimmsten Dürre an. 1 = Gras, 0 = Holz, das ändert sich nicht. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "1"))
	float DryShare01 = 0.0f;

	/** Bewegung im Wind im Vergleich zu einem Baum. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "1"))
	float SwayShare01 = 1.0f;

	/** Weicht Figuren und Autos aus. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	bool bBendsUnderFeet = false;
};

UCLASS()
class SLEDITOR_API USLPlantShapeTable : public UObject
{
	GENERATED_BODY()

public:
	/** nullptr mit Log-Fehler, wenn eine Datei fehlt oder ein Aussehen unbekannt ist. */
	static USLPlantShapeTable* Load();

	const FSLPlantShapeRow* FindPlant(FName Name) const;
	const FSLPlantLookRow* FindLook(FName Name) const;

	/** Bauplan der Rinde. nullptr, wenn das Aussehen keine eigene Textur hat. */
	const FSLTextureSetRow* FindBark(const FSLPlantShapeRow& Row) const;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	TArray<FSLPlantShapeRow> Plants;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	TArray<FSLPlantLookRow> Looks;

private:
	UPROPERTY(Transient)
	TObjectPtr<USLTextureSetTable> Textures;
};
