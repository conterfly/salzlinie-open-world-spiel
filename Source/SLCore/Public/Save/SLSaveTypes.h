// Begriffe rund ums Speichern: Platz, Ergebnis und Sperrgrund.

#pragma once

#include "CoreMinimal.h"

#include "SLSaveTypes.generated.h"

/** Ausgang eines Speicher- oder Ladevorgangs. */
UENUM(BlueprintType)
enum class ESLSaveResult : uint8
{
	Ok,

	/** Geladen, aber die Datei war defekt und kam aus einer Sicherung. */
	Restored,

	/** Es läuft schon ein Vorgang. */
	Busy,

	/** Gerade gesperrt, siehe ESLSaveLock. */
	Locked,

	/** Platz leer oder Nummer zu groß. */
	NotFound,

	/** Datei und alle Sicherungen sind defekt. */
	Damaged,

	/** Älter als die letzten fünf Fassungen. */
	TooOld,

	/** Aus einer neueren Fassung des Spiels. */
	TooNew,

	/** Mindestens ein Block ließ sich nicht schreiben, z. B. wegen eines Zeigers darin. */
	BadBlock,

	/** Mehr als die erlaubte Größe je Stand. */
	TooLarge,

	DiskFull,
	WriteFailed
};

/** Gründe, aus denen gerade nicht gespeichert werden darf. */
UENUM(BlueprintType)
enum class ESLSaveLock : uint8
{
	/** Zwischensequenz (Modul 087). */
	Cinematic,

	/** Figur in der Luft oder gestürzt. */
	Fall,

	/** Figurenwechsel läuft (Modul 039). */
	CharacterSwitch,

	/** Figur steigt gerade ein oder aus. */
	VehicleEntry,

	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class ESLSaveKind : uint8
{
	Manual,
	Auto
};

/** Speicherplatz. Die Nummern beginnen bei 1. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLSaveSlot
{
	GENERATED_BODY()

	/** Bei Auto heißt das: Der älteste automatische Platz wird überschrieben. */
	static constexpr int32 AnyIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Save")
	ESLSaveKind Kind = ESLSaveKind::Manual;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Save", meta = (ClampMin = "0", ClampMax = "99"))
	int32 Index = 1;

	static FSLSaveSlot Manual(int32 InIndex) { return FSLSaveSlot(ESLSaveKind::Manual, InIndex); }
	static FSLSaveSlot Auto(int32 InIndex = AnyIndex) { return FSLSaveSlot(ESLSaveKind::Auto, InIndex); }

	FSLSaveSlot() = default;
	FSLSaveSlot(ESLSaveKind InKind, int32 InIndex)
		: Kind(InKind)
		, Index(InIndex)
	{
	}

	/** Dateiname ohne Endung, z. B. SL_Slot03 oder SL_Auto1. */
	FString GetFileStem() const
	{
		if (Kind == ESLSaveKind::Auto)
		{
			return Index == AnyIndex ? FString(TEXT("SL_Auto")) : FString::Printf(TEXT("SL_Auto%d"), Index);
		}
		return FString::Printf(TEXT("SL_Slot%02d"), Index);
	}

	bool operator==(const FSLSaveSlot& Other) const { return Kind == Other.Kind && Index == Other.Index; }
};
