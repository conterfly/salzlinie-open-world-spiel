// Grafikeinstellungen für Tests: Das Fenster bleibt, wie es ist, und die Datei des Spielers wird nicht angefasst (Modul 030).

#pragma once

#include "CoreMinimal.h"
#include "Graphics/SLGraphicsSettings.h"
#include "Scalability.h"

#include "SLTestGraphicsSettings.generated.h"

UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class USLTestGraphicsSettings final : public USLGraphicsSettings
{
	GENERATED_BODY()

public:
	/** Auflösungen, die an das Fenster gegangen wären. */
	TArray<FIntPoint> SentSizes;

protected:
	/** Bestätigt sofort, wie es die Engine nach jeder neuen Fenstergröße tut. */
	virtual void SendVideoMode() override
	{
		SentSizes.Add(GetScreenResolution());
		ConfirmVideoMode();
	}
};

/** Solange es lebt, schreiben und lesen alle Grafikeinstellungen eine eigene Datei. Stellt am Ende auch die Konsolenvariablen zurück. */
class FSLTestGraphicsFile
{
public:
	FSLTestGraphicsFile();
	~FSLTestGraphicsFile();

	FSLTestGraphicsFile(const FSLTestGraphicsFile&) = delete;
	FSLTestGraphicsFile& operator=(const FSLTestGraphicsFile&) = delete;

	static USLTestGraphicsSettings* MakeSettings();

private:
	FString OldFile;
	Scalability::FQualityLevels OldLevels;
	FString TestFile;
	TMap<FString, FString> OldValues;
};
