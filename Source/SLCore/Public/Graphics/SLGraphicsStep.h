// Eine Stufe einer Grafikoption, eine Zeile in SourceData/030_Grafikeinstellungen/SLGraphicsStep.csv.

#pragma once

#include "CoreMinimal.h"

#include "SLGraphicsStep.generated.h"

USTRUCT(BlueprintType)
struct SLCORE_API FSLGraphicsStep
{
	GENERATED_BODY()

	/** So fängt eine Variable an, die erst nach einem Neustart wirkt. */
	static constexpr TCHAR RestartMark = TEXT('!');

	/** Option, zu der die Stufe gehört. Die Stufen stehen von billig nach teuer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics", meta = (SLRequired))
	FName Option;

	/** Steht so in den gespeicherten Einstellungen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics", meta = (SLRequired))
	FName Step;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics", meta = (SLRequired))
	FText Label;

	/**
	 * Konsolenvariablen als Name=Wert, z. B. sg.ShadowQuality=2. Alle Stufen einer Option setzen dieselben Namen, sonst bliebe beim Wechsel etwas stehen.
	 * Mit ! davor schreibt das Spiel den Wert in die Engine.ini, und er gilt ab dem nächsten Start.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics")
	TArray<FString> Variables;

	/** Zahl für die Option selbst, siehe ESLGraphicsKind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics", meta = (ClampMin = "0", ClampMax = "1000"))
	float SettingNumber = 0.0f;

	/** Rechenzeit auf dem Zielsystem: RTX 4070, 2560 x 1440, TSR Quality. [PRÜFEN] mit SL.Render.030.TargetFps und stat gpu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "0", ClampMax = "30"))
	float GpuMs = 0.0f;

	/** Speicher auf der Grafikkarte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "0", ClampMax = "24000"))
	float MemoryMB = 0.0f;

	/** Zerlegt Name=Wert. false, wenn das Gleichheitszeichen fehlt. bOutRestart: Wirkt erst nach einem Neustart. */
	static bool SplitVariable(const FString& Variable, FString& OutName, FString& OutValue, bool& bOutRestart);
};
