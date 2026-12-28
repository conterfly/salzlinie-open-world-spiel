// Liest Felder aus einem Payload, dessen Typ der Bus nicht kennt.

#pragma once

#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "StructUtils/InstancedStruct.h"
#include "Templates/Function.h"

class FObjectProperty;
class FStructProperty;
class UStruct;

namespace SLEventPayload
{
	/** Besucht alle Zeiger auf Objekte, auch in Structs und Arrays, aber nicht in Maps und Sets. Ohne Zeiger kostet das fast nichts. */
	void VisitObjects(const UStruct& Struct, void* Memory, TFunctionRef<void(const FObjectProperty& /*Property*/, void* /*Value*/)> Visitor);

	/** Feld Location mit einem FVector oder nullptr. */
	const FStructProperty* FindLocationField(const UStruct& Struct);

	/** Objekt in einem Feld. Nicht gesetzt, wenn es das Feld nicht gibt oder es kein Objekt enthält. */
	TOptional<UObject*> GetObject(const FInstancedStruct& Payload, FName Field);

	/** Zahl in einem Feld. Nicht gesetzt, wenn es das Feld nicht gibt oder es keine Zahl ist. */
	TOptional<double> GetNumber(const FInstancedStruct& Payload, FName Field);
}
