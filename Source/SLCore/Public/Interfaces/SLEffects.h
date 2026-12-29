// Schnittstelle ISLEffects. Implementiert von Modul 028.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"
#include "UObject/Interface.h"

#include "SLEffects.generated.h"

struct FSLFootprint;

/** Was ein Reifen gerade am Boden macht. Fahrzeuge melden das in jedem Bild für jedes Rad mit Bodenkontakt. */
struct FSLTireMotion
{
	/** Berührpunkt in der Welt in cm. */
	FVector Place = FVector::ZeroVector;
	FVector Normal = FVector::UpVector;

	/** Tempo des Rads über dem Boden in m/s. */
	FVector MoveMs = FVector::ZeroVector;

	/** So schnell reibt das Gummi über den Boden. Bei durchdrehenden Rädern auch im Stand groß. */
	float RubMs = 0.0f;

	/** Schlupf: 0 = rollt, 100 = blockiert oder dreht im Stand durch. */
	float SlipPct = 0.0f;

	/** Fahrzeug und Nummer des Rads. */
	const UObject* Owner = nullptr;
	int32 Wheel = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLEffects : public UInterface
{
	GENERATED_BODY()
};

/** Spielt Effekte aus dem Katalog. Die Tags stehen in SLFxTags.h. Zu weit weg oder über dem Budget entsteht nichts. */
class SLCORE_API ISLEffects
{
	GENERATED_BODY()

public:
	/**
	 * Einmaliger Effekt, im nächsten Bild zu sehen. Normal zeigt von der Fläche weg, Strength01 bestimmt Menge und Größe.
	 * MoveMs gibt den Teilchen das Tempo der Quelle mit, z. B. das eines Autos. false, wenn nichts entstanden ist.
	 */
	virtual bool Play(const FGameplayTag& Effect, const FVector& Place, const FVector& Normal, float Strength01 = 1.0f, const FVector& MoveMs = FVector::ZeroVector) = 0;

	/** Einschlag auf dem Boden: fragt den Untergrund und nimmt den passenden Effekt. */
	virtual bool PlayImpact(const FVector& Place, const FVector& Normal, float Strength01 = 1.0f) = 0;

	/** Effekt, der läuft, bis Stop kommt, z. B. ein Feuer. Liefert seine Nummer, 0 bei einem unbekannten Tag. Weit weg wartet er unsichtbar. */
	virtual int32 Start(const FGameplayTag& Effect, const FVector& Place, const FVector& Normal, float Strength01 = 1.0f) = 0;

	/** Es kommt nichts mehr nach, was schon fliegt, verschwindet von selbst. */
	virtual void Stop(int32 EffectId) = 0;

	/** Reifenrauch, Staubfahne oder Gischt, je nach Boden. */
	virtual void AddTireMotion(const FSLTireMotion& Motion, const FSLSurfaceState& Ground) = 0;

	/** Staub, Matsch oder Spritzer unter einem Schuh. */
	virtual void AddStep(const FSLFootprint& Print, const FSLSurfaceState& Ground) = 0;
};
