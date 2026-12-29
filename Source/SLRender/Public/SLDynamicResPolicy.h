// Stellt die dynamische Auflösung der Engine nach den Grafikeinstellungen ein (Modul 030).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"

#include "SLDynamicResPolicy.generated.h"

class USLGraphicsSettings;

/** Regler der Engine, alles in Prozent oder Millisekunden. */
struct SLRENDER_API FSLDynamicResValues
{
	/** Kleinste und größte Kantenlänge des gezeichneten Bildes, bezogen auf den Schirm. */
	float MinPct = 0.0f;
	float MaxPct = 0.0f;

	/** Zeit für ein Bild. Zwei Bilder darüber, und die Engine senkt die Auflösung sofort. */
	float FrameMs = 0.0f;

	/** Reserve unter FrameMs, auf die sie im Normalfall zielt. */
	float HeadroomPct = 0.0f;
};

/**
 * Die Regelung selbst kommt aus der Engine: Sie kennt die Zeiten der Grafikkarte Bild für Bild.
 * Hier stehen nur Grenzen und Ziel. Ob sie läuft, entscheidet die Option DynamicResolution.
 */
UCLASS()
class SLRENDER_API USLDynamicResPolicy final : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Grenzen und Ziel zu den gewählten Einstellungen. */
	static FSLDynamicResValues MakeValues(const USLGraphicsSettings& Settings);

	static void Apply(const USLGraphicsSettings& Settings);

private:
	FDelegateHandle AppliedHandle;
};
