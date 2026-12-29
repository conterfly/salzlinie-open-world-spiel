// Teil der Aufnahmen für einen Zweck, z. B. PSD_Jog: ein Eintrag je Bild mit seinen Merkmalen, sortiert nach Gangart.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SLMotionClips.h"
#include "SLMotionSchema.h"

#include "SLMotionDatabase.generated.h"

/** Zusammenhängende Einträge einer Gangart. */
USTRUCT(BlueprintType)
struct FSLMotionStyleRange
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Motion")
	FName Style;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Motion")
	int32 FirstIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (ClampMin = "1"))
	int32 EntryNum = 0;
};

/** Ergebnis einer Suche. Beim Start enthält Cost den Wert, den ein Treffer unterbieten muss. */
struct FSLMotionHit
{
	FSLMotionPlace Place;
	float Cost = UE_BIG_NUMBER;
};

UCLASS(BlueprintType)
class SLCHARACTER_API USLMotionDatabase : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Ersetzt den Inhalt. MirroredStyles sind die Gangarten, die auch seitenverkehrt gelten. */
	void Build(const USLMotionClips& InClips, const USLMotionSchema& Schema, ESLMotionLabel InLabel, const TArray<FName>& MirroredStyles);

	bool HasStyle(FName Style) const { return FindRange(Style) != nullptr; }

	/**
	 * Sucht den Eintrag mit dem kleinsten Abstand zu Query (normalisiert). Ist er kleiner als InOutBest.Cost, wird InOutBest ersetzt.
	 * Stellen kurz vor und nach Current zählen nicht, dorthin kommt die laufende Aufnahme von selbst.
	 */
	void Search(FName Style, const FSLMotionFeatures& Query, const FSLMotionPlace& Current, FSLMotionHit& InOutBest) const;

	static float GetCost(const FSLMotionFeatures& Left, const FSLMotionFeatures& Right);

	int32 GetEntryCount() const { return Entries.Num(); }
	int64 GetSizeBytes() const;
	const USLMotionClips* GetClips() const { return Clips; }

	virtual void Serialize(FArchive& Ar) override;
	virtual void PostLoad() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Motion")
	ESLMotionLabel Label = ESLMotionLabel::Walk;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (SLRequired, TitleProperty = "Style"))
	TArray<FSLMotionStyleRange> Styles;

private:
	/** Kleinste und größte Werte einer Gruppe von Einträgen. Liegt schon diese Hülle zu weit weg, spart die Suche die ganze Gruppe. */
	struct FBounds
	{
		float Min[FSLMotionFeatures::Count];
		float Max[FSLMotionFeatures::Count];
	};

	const FSLMotionStyleRange* FindRange(FName Style) const;
	void BuildBounds();
	bool IsNear(uint32 Entry, const FSLMotionPlace& Current) const;

	UPROPERTY(VisibleAnywhere, Category = "SL|Motion", meta = (SLRequired))
	TObjectPtr<const USLMotionClips> Clips;

	/** Nummer des Bilds in Clips mal 2, plus 1 für gespiegelt. */
	TArray<uint32> Entries;
	TArray<FSLMotionFeatures> Features;

	/** Entstehen beim Laden aus Features. */
	TArray<FBounds> SmallBounds;
	TArray<FBounds> LargeBounds;
};
