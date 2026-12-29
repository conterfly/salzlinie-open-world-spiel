// Macht die Vorschaubilder des Grafikmenüs im laufenden Spiel (Modul 030), Befehl sl.Graphics.Previews.
//
// Jedes Bild zeigt die Szene vor der Kamera: links die einfachste, rechts die beste Stufe einer Option. Eigene Aufnahmen, keine fremden Bilder.
// Ergebnis: SourceData/030_Grafikeinstellungen/Vorschau/<Option>.png, 960 x 540. Tools/CreateAssets.ps1 übernimmt sie in DA_QualityPresets.

#pragma once

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Containers/Ticker.h"
#include "Graphics/SLQualityPresets.h"

class FSLPreviewShoot
{
public:
	static constexpr int32 Width = 960;
	static constexpr int32 Height = 540;

	~FSLPreviewShoot();

	/** false mit Log-Meldung, wenn schon Bilder entstehen oder kein Spiel mit Bild läuft. */
	bool Begin(UWorld& InWorld);

	/** Verkleinert ein Bild auf Width x Height. Jeder Punkt ist das Mittel der Punkte darunter. */
	static TArray<FColor> Shrink(const TArray<FColor>& Pixels, FIntPoint Size);

	/** Links Low, rechts High, dazwischen eine helle Linie. Beide müssen Width x Height groß sein. */
	static TArray<FColor> Join(const TArray<FColor>& Low, const TArray<FColor>& High);

	static FString GetFileName(FName Option);

private:
	bool Tick(float DeltaTime);

	/** Stellt die billigste oder teuerste Stufe der Option ein. Optionen ohne eigene Variablen bleiben, wie sie sind. */
	void ShowStep(bool bBest);
	bool Capture(TArray<FColor>& OutPixels) const;
	void End();

	TWeakObjectPtr<UWorld> World;
	FTSTicker::FDelegateHandle TickHandle;
	USLQualityPresets::FChoices OldChoices;
	TArray<FColor> LowPixels;
	int32 OptionIndex = 0;
	float WaitSec = 0.0f;
	bool bShowsBest = false;
	int32 SavedCount = 0;
};

#endif
