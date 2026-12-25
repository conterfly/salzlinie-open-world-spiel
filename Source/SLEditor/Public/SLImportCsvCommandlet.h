// Importiert eine CSV-Datei ohne geöffneten Editor. Aufruf über Tools/ImportCsv.ps1

#pragma once

#include "Commandlets/Commandlet.h"
#include "CoreMinimal.h"

#include "SLImportCsvCommandlet.generated.h"

/** Parameter: -Csv=<Datei> -Class=<z. B. SLItemDef> -Folder=<z. B. /Game/SL/Economy/076_Ausruestung> */
UCLASS()
class USLImportCsvCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USLImportCsvCommandlet();

	/** 0 ohne Fehler, sonst 1. Fehlerfreie Zeilen sind in beiden Fällen importiert. */
	virtual int32 Main(const FString& Params) override;
};
