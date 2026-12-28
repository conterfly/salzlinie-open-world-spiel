#include "Debug/SLDebugRegistry.h"

#include "CoreGlobals.h"
#include "Debug/SLDebugLogCapture.h"
#include "Debug/SLDebugPresets.h"
#include "HAL/IConsoleManager.h"
#include "Misc/OutputDeviceRedirector.h"

TArray<FSLDebugCommand> FSLDebugRegistry::Collect(const UWorld* World)
{
	TArray<FSLDebugCommand> Commands;
	IConsoleManager::Get().ForEachConsoleObjectThatStartsWith(FConsoleObjectVisitor::CreateLambda([&Commands](const TCHAR* Name, IConsoleObject* Object)
	{
		if (Object->TestFlags(ECVF_Unregistered))
		{
			return;
		}
		FSLDebugCommand& Command = Commands.AddDefaulted_GetRef();
		Command.Name = Name;
		Command.Category = ReadCategory(Command.Name);
		Command.Help = Object->GetHelp();
		Command.bVariable = Object->AsVariable() != nullptr;
		if (Command.bVariable && Object->IsVariableBool())
		{
			Command.Presets = { TEXT("0"), TEXT("1") };
		}
	}), Prefix);

	// Erst hier, denn das Lesen der Werte kann Assets laden, und dabei können neue Konsolenvariablen entstehen.
	for (FSLDebugCommand& Command : Commands)
	{
		TArray<FString> Presets = FSLDebugPresets::Find(Command.Name, World);
		if (!Presets.IsEmpty())
		{
			Command.Presets = MoveTemp(Presets);
		}
	}
	Commands.Sort([](const FSLDebugCommand& Left, const FSLDebugCommand& Right) { return Left.Name < Right.Name; });
	return Commands;
}

FString FSLDebugRegistry::ReadCategory(const FString& Name)
{
	TArray<FString> Parts;
	Name.ParseIntoArray(Parts, TEXT("."), /*InCullEmpty*/ false);
	const bool bValid = Parts.Num() == 3 && Parts[0] == TEXT("sl") && !Parts[1].IsEmpty() && !Parts[2].IsEmpty();
	return bValid ? Parts[1] : FString();
}

bool FSLDebugRegistry::Run(UWorld* World, const FString& Line, TArray<FString>& OutLines)
{
	FSLDebugLogCapture Capture;
	GLog->AddOutputDevice(&Capture);
	const bool bKnown = IConsoleManager::Get().ProcessUserConsoleInput(*Line, Capture, World);
	GLog->FlushThreadedLogs();
	GLog->RemoveOutputDevice(&Capture);
	OutLines = Capture.TakeLines();
	if (!bKnown)
	{
		OutLines.Add(FString::Printf(TEXT("Unbekannter Befehl: %s"), *Line));
	}
	return bKnown;
}
