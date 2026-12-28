// Bauplan der eigenen Oberflächentexturen. Gefüllt aus SourceData/025_Materialien, wird nicht gespeichert.
// EditAnywhere ist nötig, weil der CSV-Import nur solche Felder füllt.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLTextureSetTable.generated.h"

UENUM()
enum class ESLTexturePattern : uint8
{
	/** Nur Körnung: Putz, Beton, Erde. */
	Noise,
	/** Rechtecke mit Fugen: Backstein, Platten, Dachziegel. */
	Tiles,
	/** Unregelmäßige Steine: Pflaster, Kies, Asphalt. */
	Stones,
	/** Gekreuzte Fäden: Markisenstoff. */
	Weave,
	/** Dicke Schuppen mit tiefen Rissen: Rinde der Kiefer. V läuft bei allen Rinden am Stamm hoch. */
	Plates,
	/** Lange, verzweigte Risse: Rinde von Eiche, Mammutbaum und Zypresse. */
	Furrows,
	/** Glatte Flecken, wo sich Rinde abgelöst hat: Platane und Eukalyptus. */
	Flakes,
	/** Feine Fasern mit Ringen, wo Blätter saßen: Palme und Yucca. */
	Fibers,
	/** Mittelrippe und Seitenadern eines Blatts. Eine Textur ist genau ein Blatt. */
	Veins,
	/** Feine Längsrillen: Halme und Kakteen. */
	Stripes,
	/** Helle, glatte Rinde mit kurzen dunklen Querstrichen und schwarzen Narben: Birke. */
	Lenticels
};

/** Ein Satz T_<Name>_BaseColor, _Normal und _ORM. Farbe bringt erst das Material dazu, die Textur ist fast grau. */
USTRUCT()
struct FSLTextureSetRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "SL|Material")
	FName Name;

	UPROPERTY(EditAnywhere, Category = "SL|Material")
	ESLTexturePattern Pattern = ESLTexturePattern::Noise;

	/** Kantenlänge in Pixeln, eine Zweierpotenz. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "4", ClampMax = "4096"))
	int32 SizeCount = 2048;

	/** Kantenlänge in der Welt, für die das Muster gezeichnet ist. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0.1", ClampMax = "20"))
	float SizeM = 2.0f;

	/** Steine, Platten, Fäden, Risse oder Fasern je Kante. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "1", ClampMax = "1024"))
	int32 ColumnCount = 1;

	/** Bei Fasern die Ringe, bei Blättern die Paare der Seitenadern. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "1", ClampMax = "1024"))
	int32 RowCount = 1;

	/** Versatz jeder zweiten Reihe. Braucht eine gerade Zahl Reihen, sonst passt die Textur nicht an sich selbst. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0", ClampMax = "1"))
	float RowShift01 = 0.0f;

	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0", ClampMax = "10"))
	float JointCm = 0.0f;

	/** Höhe der Steine über der Fuge oder Dicke der Fäden. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0", ClampMax = "10"))
	float DepthCm = 0.0f;

	/** So viel dunkler ist die Fuge. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0", ClampMax = "0.9"))
	float JointShade01 = 0.0f;

	/** So viel dunkler ist der dunkelste Stein. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0", ClampMax = "0.9"))
	float CellShade01 = 0.0f;

	/** Gröbste Flecken je Kante. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "1", ClampMax = "256"))
	int32 NoiseCount = 8;

	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0", ClampMax = "20"))
	float NoiseCm = 0.0f;

	/** So viel dunkler ist der dunkelste Fleck. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0", ClampMax = "0.9"))
	float NoiseShade01 = 0.0f;

	/** Dunkle Stellen werden um diesen Anteil wärmer im Ton. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0", ClampMax = "0.9"))
	float WarmShade01 = 0.0f;

	/** So viel glatter ist die glatteste Stelle. */
	UPROPERTY(EditAnywhere, Category = "SL|Material", meta = (ClampMin = "0", ClampMax = "0.9"))
	float GlossShade01 = 0.0f;

	/** Nur eine Maske T_<Name> statt drei Texturen. */
	UPROPERTY(EditAnywhere, Category = "SL|Material")
	bool bMaskOnly = false;
};

UCLASS(Transient)
class SLEDITOR_API USLTextureSetTable : public UObject
{
	GENERATED_BODY()

public:
	/** Satz ohne Muster, Vorgabe aller Mastermaterialien. Wer ihn benutzt, hat noch keine eigenen Texturen. */
	static const TCHAR* GetDefaultName() { return TEXT("Default"); }

	/** Maske für MF_Dirt. */
	static const TCHAR* GetDirtMaskName() { return TEXT("DirtMask"); }

	/** nullptr mit Log-Fehler, wenn die Datei fehlt oder ein Wert nicht passt. */
	static USLTextureSetTable* Load();

	UPROPERTY()
	TArray<FSLTextureSetRow> Sets;
};
