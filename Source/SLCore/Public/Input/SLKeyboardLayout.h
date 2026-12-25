// Rechnet Tasten von der Position auf einer US-Tastatur in das aktive Tastaturlayout um.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UInputMappingContext;

/**
 * Unreal benennt Tasten nach ihrer Beschriftung. Auf einer französischen Tastatur läge W sonst an einer
 * anderen Stelle als gedacht. Nach der Umrechnung zeigt FKey::GetDisplayName die richtige Beschriftung.
 */
class SLCORE_API FSLKeyboardLayout
{
public:
	/** Taste an derselben Stelle im aktiven Layout. Betrifft nur Buchstaben, alles andere bleibt gleich. */
	static FKey ToActiveLayout(const FKey& UsKey);

	/** Der Kontext selbst, wenn alle Tasten passen, sonst eine umgerechnete Kopie. */
	static UInputMappingContext* LocalizeContext(UInputMappingContext* Context, UObject* Outer);
};
