// Woran die Suche erkennt, ob eine Aufnahme passt: Weg, Blickrichtung, Füße und Tempo. Dazu alle Zahlen für das Abspielen.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLMotionSchema.generated.h"

class USLMotionClips;
struct FSLMotionPlace;

/** Merkmale einer Stelle, alle von der Figur aus gesehen, in cm und cm/s. */
struct FSLMotionFeatures
{
	/** Zukünftige Orte und Richtungen gelten nach 1/3, 2/3 und 1 s, der frühere Ort vor 1/3 s. */
	static constexpr int32 FutureCount = 3;
	static constexpr double StepSec = 1.0 / 3.0;

	static constexpr int32 FutureStart = 0;
	static constexpr int32 DirectionStart = FutureStart + 2 * FutureCount;
	static constexpr int32 PastStart = DirectionStart + 2 * FutureCount;
	static constexpr int32 FootStart = PastStart + 2;
	static constexpr int32 FootVelocityStart = FootStart + 6;
	static constexpr int32 VelocityStart = FootVelocityStart + 6;

	/** Durch 4 teilbar, weil die Suche vier Zahlen auf einmal vergleicht. */
	static constexpr int32 Count = VelocityStart + 2;
	static_assert(Count % 4 == 0);

	float Values[Count] = {};
};

UCLASS(BlueprintType)
class SLCHARACTER_API USLMotionSchema : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Merkmale einer Stelle, noch in cm. */
	static FSLMotionFeatures Extract(const USLMotionClips& Clips, const FSLMotionPlace& Place);

	/** Bestimmt Mean und Scale aus allen Aufnahmen. Danach müssen die Datenbanken neu gebaut werden. */
	void Fit(const USLMotionClips& Clips);

	/** Macht aus cm vergleichbare Zahlen. */
	void Normalize(FSLMotionFeatures& Features) const;

	bool IsFitted() const { return Mean.Num() == FSLMotionFeatures::Count && Scale.Num() == FSLMotionFeatures::Count; }

	/** Abstand zwischen zwei Suchen je Figur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (ClampMin = "0.03", ClampMax = "1"))
	float SearchSec = 0.1f;

	/** Eine neue Aufnahme muss so viel besser passen als die laufende. Unter 1 springt die Figur seltener. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (ClampMin = "0.3", ClampMax = "1"))
	float ContinueFactor = 0.8f;

	/** Gewichte. Nach einer Änderung PSD_* löschen und Tools/CreateAssets.ps1 ausführen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (ClampMin = "0", ClampMax = "10"))
	float PathFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (ClampMin = "0", ClampMax = "10"))
	float DirectionFactor = 1.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (ClampMin = "0", ClampMax = "10"))
	float PastFactor = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (ClampMin = "0", ClampMax = "10"))
	float FootPlaceFactor = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (ClampMin = "0", ClampMax = "10"))
	float FootSpeedFactor = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (ClampMin = "0", ClampMax = "10"))
	float BodySpeedFactor = 1.0f;

	/** Nach dieser Zeit ist die Hälfte des Unterschieds zwischen zwei Aufnahmen ausgeglichen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Playback", meta = (ClampMin = "0.02", ClampMax = "0.5"))
	float BlendHalfSec = 0.09f;

	/** So viel langsamer oder schneller als in Wirklichkeit darf eine Aufnahme laufen. Den Rest gleichen längere oder kürzere Schritte aus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Playback", meta = (ClampMin = "0.5", ClampMax = "1"))
	float MinRateFactor = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Playback", meta = (ClampMin = "1", ClampMax = "2"))
	float MaxRateFactor = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Playback", meta = (ClampMin = "0.2", ClampMax = "1"))
	float MinStrideFactor = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Playback", meta = (ClampMin = "1", ClampMax = "2"))
	float MaxStrideFactor = 1.5f;

	/** Ein stehender Fuß bleibt am Platz, bis die Aufnahme ihn so weit weg haben will. Dann macht er einen Schritt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Feet", meta = (ClampMin = "2", ClampMax = "60"))
	float MaxFootOffsetCm = 20.0f;

	/** Dasselbe im Stand. Kleiner, damit die Figur nicht im Ausfallschritt stehen bleibt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Feet", meta = (ClampMin = "2", ClampMax = "60"))
	float StandFootOffsetCm = 7.0f;

	/** Dauer dieses Schritts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Feet", meta = (ClampMin = "0.05", ClampMax = "0.5"))
	float FixStepSec = 0.16f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Feet", meta = (ClampMin = "0", ClampMax = "20"))
	float FixStepLiftCm = 5.0f;

	/** Bis zu diesem Abstand von der Kamera rechnet eine Figur in jedem Bild. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Distance", meta = (ClampMin = "5", ClampMax = "500"))
	float NearRangeM = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Distance", meta = (ClampMin = "5", ClampMax = "1000"))
	float MiddleRangeM = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Distance", meta = (ClampMin = "1", ClampMax = "120"))
	float MiddleRateHz = 15.0f;

	/** Jenseits von MiddleRangeM. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Distance", meta = (ClampMin = "1", ClampMax = "120"))
	float FarRateHz = 5.0f;

	/** Mittelwert je Merkmal über alle Aufnahmen. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (SLRequired))
	TArray<float> Mean;

	/** Gewicht geteilt durch die übliche Streuung. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Search", meta = (SLRequired))
	TArray<float> Scale;
};
