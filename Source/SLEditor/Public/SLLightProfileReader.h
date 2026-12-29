// Liest Lichtprofile aus IES-Dateien (IESNA LM-63).

#pragma once

#include "CoreMinimal.h"

class UTextureLightProfile;
struct FSLLightProfile;

struct SLEDITOR_API FSLLightProfileReader
{
	/** Winkel und Lichtstärken einer Datei. false mit Log-Fehler, wenn sie fehlt oder kein Profil mit TILT=NONE ist. */
	static bool Read(const FString& FileName, FSLLightProfile& OutProfile);

	/** Dasselbe aus dem Text der Datei. false mit Grund. */
	static bool Parse(const FString& Text, FSLLightProfile& OutProfile, FString& OutProblem);

	/** Füllt die Textur wie der Import des Editors. false mit Log-Fehler, wenn die Engine die Datei ablehnt. */
	static bool WriteTexture(UTextureLightProfile& Texture, const FString& FileName);
};
