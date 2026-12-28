// Sammelt die Zeilen, die ein Befehl ins Log schreibt. Nur Kategorien des Projekts (LogSL…) und Antworten der Konsole.

#pragma once

#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "Misc/OutputDevice.h"
#include "Misc/ScopeLock.h"

class FSLDebugLogCapture final : public FOutputDevice
{
public:
	/** Mehr passt nicht ins Menü. */
	static constexpr int32 MaxLineCount = 200;

	using FOutputDevice::Serialize;

	virtual void Serialize(const TCHAR* Text, ELogVerbosity::Type Verbosity, const FName& Category) override
	{
		const FString CategoryName = Category.ToString();
		const bool bFromProject = Category.IsNone() || CategoryName.StartsWith(TEXT("LogSL")) || CategoryName == TEXT("LogConsoleResponse");
		if (!bFromProject || (Verbosity & ELogVerbosity::VerbosityMask) > ELogVerbosity::Log)
		{
			return;
		}
		// Ein Befehl kann auf anderen Threads weiterarbeiten.
		const FScopeLock Lock(&Section);
		if (Lines.Num() < MaxLineCount)
		{
			Lines.Add(Text);
		}
	}

	virtual bool CanBeUsedOnMultipleThreads() const override { return true; }

	TArray<FString> TakeLines()
	{
		const FScopeLock Lock(&Section);
		return MoveTemp(Lines);
	}

private:
	FCriticalSection Section;
	TArray<FString> Lines;
};
