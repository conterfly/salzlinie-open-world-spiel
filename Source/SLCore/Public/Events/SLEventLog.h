// Die letzten Ereignisse zum Nachlesen. Nur im Game Thread.

#pragma once

#include "CoreMinimal.h"
#include "Events/SLEventEnvelope.h"
#include "Templates/Function.h"

/** Ringpuffer. Objekte im Payload hält er nicht am Leben, zerstörte stehen als None im Export. */
class SLCORE_API FSLEventLog
{
public:
	/** Löscht alles und legt die Größe fest. 0 schaltet das Protokoll ab. */
	void Reset(int32 InCapacity);

	/** false spart die Kopie des Ereignisses. */
	bool IsEnabled() const { return Capacity > 0; }

	/** Leerer Platz für ein neues Ereignis, überschreibt das älteste. Nur gültig bis zum nächsten Aufruf und nur bei IsEnabled. */
	FSLEventEnvelope& AddSlot();

	int32 Num() const { return Entries.Num(); }

	/** Vom ältesten zum neuesten. */
	void Visit(TFunctionRef<void(FSLEventEnvelope&)> Visitor);

	/** Überschrift und eine Zeile je Ereignis, mit Semikolon und Dezimalkomma. */
	TArray<FString> MakeCsvLines();

	/** Schreibt MakeCsvLines als UTF-8 mit BOM, damit Excel die Datei ohne Nachfrage öffnet. Name der Datei oder leer bei einem Fehler. */
	FString ExportCsv(const FString& Folder);

	/** Payload als Text in einer Zeile, höchstens MaxTextCount Zeichen. */
	static FString GetPayloadText(FSLEventEnvelope& Event);

	/** Begrenzt die Datei: 10.000 Zeilen bleiben damit unter 20 MB. */
	static constexpr int32 MaxTextCount = 900;

private:
	TArray<FSLEventEnvelope> Entries;
	int32 Capacity = 0;

	/** Platz des ältesten Eintrags, sobald der Ring voll ist. */
	int32 Oldest = 0;
};
