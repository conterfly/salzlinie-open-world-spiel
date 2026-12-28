// Einstellungen zum Speichern. Asset: /Game/SL/Core/004_Speichern/DA_SaveSettings

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLSaveSettings.generated.h"

UCLASS(BlueprintType)
class SLCORE_API USLSaveSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Abstand zwischen zwei automatischen Spielständen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save", meta = (ClampMin = "30", ClampMax = "3600", Units = "s"))
	float AutoSaveIntervalSec = 300.0f;

	/** Plätze, die der Spieler selbst belegt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save", meta = (ClampMin = "1", ClampMax = "99"))
	int32 ManualSlotCount = 10;

	/** Automatische Plätze, die sich abwechseln. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save", meta = (ClampMin = "1", ClampMax = "9"))
	int32 AutoSlotCount = 3;

	/** Ältere Stände, die je Platz erhalten bleiben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save", meta = (ClampMin = "1", ClampMax = "9"))
	int32 BackupCount = 3;

	/** Größte erlaubte Datei. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save", meta = (ClampMin = "1", ClampMax = "100", Units = "MB"))
	int32 MaxFileMB = 20;

	/** Ab dieser Rechenzeit geht das Einsammeln der Zustände erst im nächsten Bild weiter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save", meta = (ClampMin = "0.1", ClampMax = "5", Units = "ms"))
	float CollectBudgetMs = 1.0f;

	/** So lange hält das Spiel nach dem Laden höchstens an, bis die Umgebung der Figur da ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save", meta = (ClampMin = "1", ClampMax = "60", Units = "s"))
	float MaxWorldWaitSec = 8.0f;

	/** Umkreis, der dafür geladen sein muss. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save", meta = (ClampMin = "10", ClampMax = "1000", Units = "m"))
	float WorldRadiusM = 150.0f;

	/** Ist das Speichern gesperrt, versucht es die Automatik nach dieser Zeit erneut. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save|Lock", meta = (ClampMin = "0.5", ClampMax = "60", Units = "s"))
	float LockRetrySec = 2.0f;

	/** So lange nach einem Stand, z. B. nach einer Mission, folgt kein automatischer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save|Lock", meta = (ClampMin = "0", ClampMax = "300", Units = "s"))
	float MinAutoGapSec = 20.0f;

	/** Hält eine Sperre länger, hat vermutlich jemand das Aufheben vergessen. Dann steht eine Warnung im Log. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Save|Lock", meta = (ClampMin = "10", ClampMax = "3600", Units = "s"))
	float LockWarnSec = 600.0f;
};
