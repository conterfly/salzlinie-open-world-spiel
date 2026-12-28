// Fehlerbericht: ein ZIP in Saved/SL/Reports mit Bild, Log, Ort, Spielstand, Ereignissen und den letzten Eingaben.

#pragma once

#include "CoreMinimal.h"
#include "Misc/DateTime.h"
#include "Tasks/Task.h"
#include "UObject/WeakObjectPtr.h"

class UGameInstance;

class SLCORE_API FSLBugReport
{
public:
	/** Was das Spiel dazu beiträgt. */
	struct FInput
	{
		/** Was der Tester geschrieben hat, darf leer sein. */
		FString Description;
		TArray<FString> RecentCommands;

		/** Aus FSLInputRecording::Encode, leer ohne Aufnahme. */
		TArray<uint8> Inputs;
	};

	/** Danach geht der Bericht ohne Bild hinaus. */
	static constexpr double ImageTimeoutSec = 1.0;

	/** So viel vom Ende des Logs kommt mit. */
	static constexpr int64 MaxLogBytes = 2 * 1024 * 1024;

	FSLBugReport();
	~FSLBugReport();

	FSLBugReport(const FSLBugReport&) = delete;
	FSLBugReport& operator=(const FSLBugReport&) = delete;

	/** false, wenn noch ein Bericht entsteht. */
	bool Start(UGameInstance& Game, FInput&& Input);

	/** Einmal je Bild, solange IsBusy gilt. true in dem Bild, in dem der Bericht fertig ist. */
	bool Update(double NowSec);

	bool IsBusy() const { return Stage != EStage::Idle; }

	/** Voller Name der letzten Datei, leer bei einem Fehler. */
	const FString& GetFile() const { return File; }
	double GetDurationSec() const { return DurationSec; }

	/** Bild statt vom Spielfenster von hier, z. B. in Tests ohne Fenster. */
	void SetImage(int32 Width, int32 Height, const TArray<FColor>& NewPixels);

	/** Anderer Ordner, z. B. in Tests. */
	void UseFolder(const FString& NewFolder) { Folder = NewFolder; }

private:
	enum class EStage : uint8
	{
		Idle,
		WaitForImage,
		Write
	};

	/** Alles, was der Hintergrundauftrag braucht. */
	struct FContent
	{
		FString Text;
		FString Events;
		TArray<uint8> Save;
		TArray<uint8> Inputs;
		TArray<FColor> Pixels;
		FIntPoint Size = FIntPoint::ZeroValue;
		FString LogFile;
		FString ZipFile;
		FDateTime Time;
	};

	static FString MakeText(UGameInstance& Game, const FInput& Input);
	static bool WriteZip(FContent& Source);
	void StopListening();

	EStage Stage = EStage::Idle;
	FContent Content;
	UE::Tasks::TTask<bool> WriteTask;
	FDelegateHandle ImageHandle;
	FString Folder;
	FString File;
	double StartSec = 0.0;
	double DurationSec = 0.0;
};
