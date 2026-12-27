// Schnittstelle ISLPosable. Implementiert von Modul 031, benutzt von Modul 050.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLPosable.generated.h"

struct FSLBodyPose;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLPosable : public UInterface
{
	GENERATED_BODY()
};

/** Figur, der ein anderes Modul Hände, Füße und Hüfte führen darf, ohne ihre Klasse zu kennen. */
class SLCORE_API ISLPosable
{
	GENERATED_BODY()

public:
	/** Zeichnet die Figur sofort in dieser Haltung. In jedem Bild nach der Physik aufrufen, bis ClearBodyPose kommt. */
	virtual void SetBodyPose(const FSLBodyPose& Pose) = 0;

	/** Ab dem nächsten Bild gilt wieder die normale Bewegung. */
	virtual void ClearBodyPose() = 0;

	/** Mitte der Handfläche in der Welt, so wie sie gerade zu sehen ist. Seite 0 ist links. */
	virtual FVector GetHandLocation(int32 Side) const = 0;

	/** Mitte zwischen den Hüftgelenken in der Welt, so wie sie gerade zu sehen ist. */
	virtual FVector GetHipsLocation() const = 0;
};
