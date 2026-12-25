#include "SLImportCsvCommandlet.h"

#include "Misc/PackageName.h"
#include "SLCsvImporter.h"
#include "SLLog.h"
#include "UObject/UObjectGlobals.h"

USLImportCsvCommandlet::USLImportCsvCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 USLImportCsvCommandlet::Main(const FString& Params)
{
	// Nicht mit FParse::Value: PowerShell setzt bei Leerzeichen das ganze Argument in Anführungszeichen.
	TArray<FString> Tokens;
	TArray<FString> Switches;
	TMap<FString, FString> Values;
	ParseCommandLine(*Params, Tokens, Switches, Values);
	const FString FileName = Values.FindRef(TEXT("Csv"));
	const FString ClassName = Values.FindRef(TEXT("Class"));
	FString Folder = Values.FindRef(TEXT("Folder"));
	if (FileName.IsEmpty() || ClassName.IsEmpty() || Folder.IsEmpty())
	{
		UE_LOG(LogSLEditor, Error, TEXT("Aufruf: -run=SLImportCsv -Csv=<Datei> -Class=<Klasse> -Folder=</Game/SL/...>"));
		return 1;
	}

	UClass* const Class = FindFirstObject<UClass>(*ClassName, EFindFirstObjectOptions::NativeFirst);
	if (Class == nullptr)
	{
		UE_LOG(LogSLEditor, Error, TEXT("Die Klasse %s gibt es nicht. Ohne U davor schreiben, z. B. SLItemDef"), *ClassName);
		return 1;
	}
	Folder.RemoveFromEnd(TEXT("/"));
	if (!Folder.StartsWith(TEXT("/Game/SL/")) || !FPackageName::IsValidLongPackageName(Folder))
	{
		UE_LOG(LogSLEditor, Error, TEXT("Der Ordner %s liegt nicht unter /Game/SL/, dort findet das Spiel ihn nicht"), *Folder);
		return 1;
	}

	const FSLCsvResult Result = NewObject<USLCsvImporter>()->ImportFile(FileName, *Class, Folder, ESLCsvMode::Update);
	UE_LOG(LogSLEditor, Display, TEXT("CSV-Import: %d neu, %d aktualisiert, %d Fehler"), Result.CreatedCount, Result.UpdatedCount, Result.Errors.Num());
	return Result.Errors.IsEmpty() ? 0 : 1;
}
