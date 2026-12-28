// Zeichnet laufend die Eingaben der letzten 60 s auf und spielt sie wieder ab.
//
// Aufnahme: ASLPlayerController reicht jede Taste und jedes Bild hierher. Alle 10 s merkt sich der Rekorder den Stand
// der Welt über das Speichersystem (Modul 004) und beginnt einen neuen Abschnitt. Alte Abschnitte fallen hinten heraus.
//
// Wiedergabe: Stand vom Anfang herstellen, danach dieselben Tasten in Schritten von genau 1/60 s. Die Blickrichtung kommt
// aus der Aufnahme, sonst summieren sich kleine Drehfehler. Zeitlupe wird nicht aufgezeichnet.

#pragma once

#include "CoreMinimal.h"
#include "Debug/SLInputRecording.h"
#include "UObject/Object.h"
#include "UObject/WeakObjectPtr.h"

#include "SLInputRecorder.generated.h"

class ASLPlayerController;
struct FInputKeyEventArgs;

UCLASS()
class SLCORE_API USLInputRecorder final : public UObject
{
	GENERATED_BODY()

public:
	/** Ergebnis einer Wiedergabe. */
	struct FDrift
	{
		double MaxCm = 0.0;
		double EndCm = 0.0;

		/** Weg aller Korrekturen zusammen. Mehr als ein halbes Bild Laufweg je Taste (rund 5 cm) heißt: Etwas im Spiel hängt von der Bildrate ab. */
		double CorrectedCm = 0.0;
	};

	/** So viel bleibt mindestens erhalten. */
	static constexpr double KeepSec = 60.0;
	static constexpr double SegmentSec = 10.0;
	static constexpr double ReplayStepSec = 1.0 / 60.0;

	/** Dieser Teil der Abweichung verschwindet je Schritt. Bei wenigen cm sind das Millimeter, das sieht man nicht. */
	static constexpr double CorrectionShare = 0.1;

	/** Ab hier lief etwas anders als bei der Aufnahme. Das soll man sehen, also bleibt es unkorrigiert. */
	static constexpr double MaxCorrectionCm = 50.0;

	/** So lange wartet ein neuer Abschnitt höchstens, bis die Figur nicht mehr klettert oder einsteigt. */
	static constexpr double MaxDelaySec = 10.0;

	/** Beginnt eine neue Aufnahme für diesen Spieler. */
	void StartRecording(ASLPlayerController& Controller);
	void StopRecording();
	bool IsRecording() const { return bRecording; }

	/** Kopie der Aufnahme, mindestens die letzten 60 s, wenn es so viele gibt. Ungültig ohne Aufnahme. */
	FSLInputRecording GetRecording() const;

	/** false, wenn die Aufnahme ungültig ist oder zu einer anderen Karte gehört. Beendet eine laufende Aufnahme. */
	bool StartReplay(ASLPlayerController& Controller, const FSLInputRecording& NewRecording);
	void StopReplay();
	bool IsReplaying() const { return bReplaying; }

	/** Abweichung des Ortes in der laufenden oder letzten Wiedergabe. */
	const FDrift& GetDrift() const { return Drift; }

	/** Hält die Wiedergabe auf echtem Tempo. Aus in Tests. */
	void SetPaced(bool bInPaced) { bPaced = bInPaced; }

	// ---- Aufrufe von ASLPlayerController ----

	/** Vor jeder Taste. false heißt: verwerfen, denn während der Wiedergabe zählt nur die Aufnahme. */
	bool HandleInput(const FInputKeyEventArgs& Args);

	/** Am Anfang jedes Bildes, bevor die Engine die Tasten auswertet. */
	void BeginFrame(ASLPlayerController& Controller, double DeltaSec);

private:
	/** Eine Taste aus der Aufnahme und das Bild der Wiedergabe, in dem sie kommt. */
	struct FScheduled
	{
		int32 Step = 0;
		int32 EventIndex = 0;
	};

	void RecordFrame(ASLPlayerController& Controller, double DeltaSec);
	void BeginSegment(ASLPlayerController& Controller);
	bool NeedsSegment(const ASLPlayerController& Controller) const;
	void ReplayFrame(ASLPlayerController& Controller);
	void CorrectDrift(const ASLPlayerController& Controller, const FVector& RecordedLocation);
	void BuildSchedule();
	void Send(ASLPlayerController& Controller, const FSLInputEvent& Event);
	static FSLInputFrame Measure(const ASLPlayerController& Controller);
	static void RestoreMotion(const ASLPlayerController& Controller, const FSLInputFrame& Frame);

	TWeakObjectPtr<ASLPlayerController> Owner;
	bool bRecording = false;
	bool bReplaying = false;
	bool bPaced = true;

	// ---- Aufnahme ----

	/** Der letzte Abschnitt wächst noch. */
	TArray<FSLInputRecording> Segments;

	/** Seit dem letzten Bild angekommen. */
	TArray<FSLInputEvent> Arrived;

	/** Gedrückte Tasten und ausgelenkte Sticks. */
	TMap<FName, FSLInputEvent> Held;

	// ---- Wiedergabe ----

	FSLInputRecording Recording;
	TArray<FScheduled> Schedule;
	int32 NextScheduled = 0;
	int32 NextSeed = 0;
	int32 Step = 0;
	bool bSending = false;
	FDrift Drift;
	double ReplayStartSec = 0.0;

	/** Einstellungen der Engine vor der Wiedergabe. */
	bool bOldFixedStep = false;
	double OldStepSec = 0.0;
};
