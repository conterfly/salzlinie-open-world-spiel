#include "Save/SLSaveStore.h"

#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Save/SLSaveData.h"
#include "Save/SLSaveFile.h"
#include "Serialization/Archive.h"
#include "SLLog.h"
#include "Templates/UniquePtr.h"

namespace
{
	constexpr int64 ChunkBytes = 256 * 1024;

	/** So viel Platz bleibt auf dem Datenträger frei, damit Logs und Auslagerung weiterlaufen. */
	constexpr uint64 ReserveBytes = 64 * 1024 * 1024;

	/** Anteil des Schreibens am ganzen Vorgang, der Rest gehört zum Umbenennen. */
	constexpr double WriteShare = 0.8;

	bool Rename(const FString& From, const FString& To)
	{
		return IFileManager::Get().Move(*To, *From, /*Replace*/ true, /*EvenIfReadOnly*/ true);
	}

	bool LoadIntact(const FString& FileName, TArray<uint8>& OutBytes)
	{
		return FFileHelper::LoadFileToArray(OutBytes, *FileName, FILEREAD_Silent) && FSLSaveFile::IsIntact(OutBytes);
	}
}

FSLSaveStore::FSLSaveStore(const FString& InFolder, int32 InBackupCount, int64 InMaxBytes)
	: Folder(InFolder)
	, BackupCount(FMath::Max(InBackupCount, 0))
	, MaxBytes(InMaxBytes)
{
}

FString FSLSaveStore::GetDefaultFolder()
{
	return FPaths::ProjectSavedDir() / TEXT("SaveGames");
}

FString FSLSaveStore::GetFileName(const FSLSaveSlot& Slot, int32 BackupIndex) const
{
	const FString Extension = BackupIndex == 0 ? FString(TEXT(".sav")) : FString::Printf(TEXT(".bak%d"), BackupIndex);
	return Folder / Slot.GetFileStem() + Extension;
}

ESLSaveResult FSLSaveStore::Write(const FSLSaveSlot& Slot, const FSLSaveData& Data) const
{
	return Write(Slot, Data, [](double) { return true; });
}

ESLSaveResult FSLSaveStore::Write(const FSLSaveSlot& Slot, const FSLSaveData& Data, FKeepGoing KeepGoing) const
{
	const TArray<uint8> Bytes = FSLSaveFile::Encode(Data);
	if (Bytes.IsEmpty())
	{
		UE_LOG(LogSLCore, Error, TEXT("Spielstand %s laesst sich nicht packen"), *Slot.GetFileStem());
		return ESLSaveResult::WriteFailed;
	}
	if (Bytes.Num() > MaxBytes)
	{
		UE_LOG(LogSLCore, Error, TEXT("Spielstand %s ist mit %.1f MB zu gross, erlaubt sind %.0f MB"), *Slot.GetFileStem(), Bytes.Num() / 1048576.0, MaxBytes / 1048576.0);
		return ESLSaveResult::TooLarge;
	}

	const FString TempName = Folder / Slot.GetFileStem() + TEXT(".tmp");
	const ESLSaveResult Result = WriteTemp(TempName, Bytes, KeepGoing);
	if (Result != ESLSaveResult::Ok)
	{
		return Result;
	}
	if (!Rotate(Slot, KeepGoing) || !Rename(TempName, GetFileName(Slot)))
	{
		UE_LOG(LogSLCore, Error, TEXT("Spielstand %s laesst sich nicht umbenennen, der alte bleibt"), *Slot.GetFileStem());
		return ESLSaveResult::WriteFailed;
	}
	UE_LOG(LogSLCore, Display, TEXT("Spielstand %s gespeichert, %.2f MB"), *Slot.GetFileStem(), Bytes.Num() / 1048576.0);
	return ESLSaveResult::Ok;
}

ESLSaveResult FSLSaveStore::WriteTemp(const FString& FileName, const TArray<uint8>& Bytes, FKeepGoing KeepGoing) const
{
	IFileManager& Files = IFileManager::Get();
	Files.MakeDirectory(*Folder, /*Tree*/ true);

	uint64 TotalBytes = 0;
	uint64 FreeBytes = 0;
	if (FPlatformMisc::GetDiskTotalAndFreeSpace(Folder, TotalBytes, FreeBytes) && FreeBytes < static_cast<uint64>(Bytes.Num()) + ReserveBytes)
	{
		UE_LOG(LogSLCore, Error, TEXT("Datentraeger fast voll, nur noch %.0f MB frei. Der alte Spielstand bleibt"), FreeBytes / 1048576.0);
		return ESLSaveResult::DiskFull;
	}

	const TUniquePtr<FArchive> Writer(Files.CreateFileWriter(*FileName, FILEWRITE_EvenIfReadOnly));
	if (!Writer.IsValid())
	{
		UE_LOG(LogSLCore, Error, TEXT("%s laesst sich nicht anlegen"), *FileName);
		return ESLSaveResult::WriteFailed;
	}
	bool bKeepGoing = true;
	for (int64 Offset = 0; Offset < Bytes.Num() && bKeepGoing && !Writer->IsError(); Offset += ChunkBytes)
	{
		const int64 Size = FMath::Min<int64>(ChunkBytes, Bytes.Num() - Offset);
		// Der Schreiber ändert nichts, Serialize nimmt nur keinen const-Zeiger.
		Writer->Serialize(const_cast<uint8*>(Bytes.GetData() + Offset), Size);
		bKeepGoing = KeepGoing(WriteShare * static_cast<double>(Offset + Size) / Bytes.Num());
	}
	// Auf einem vollen Datenträger meldet oft erst Close den Fehler.
	const bool bWritten = Writer->Close() && !Writer->IsError();
	if (!bKeepGoing)
	{
		return ESLSaveResult::WriteFailed;
	}

	// Zurücklesen: Was der Datenträger verfälscht hat, darf keinen guten Stand ersetzen.
	TArray<uint8> Check;
	if (!bWritten || !LoadIntact(FileName, Check) || Check.Num() != Bytes.Num())
	{
		UE_LOG(LogSLCore, Error, TEXT("%s ist nicht vollstaendig geschrieben. Der alte Spielstand bleibt"), *FileName);
		Files.Delete(*FileName, /*RequireExists*/ false, /*EvenReadOnly*/ true, /*Quiet*/ true);
		return ESLSaveResult::WriteFailed;
	}
	return ESLSaveResult::Ok;
}

bool FSLSaveStore::Rotate(const FSLSaveSlot& Slot, FKeepGoing KeepGoing) const
{
	IFileManager& Files = IFileManager::Get();
	const FString Current = GetFileName(Slot);
	if (!Files.FileExists(*Current) || BackupCount == 0)
	{
		return true;
	}

	TArray<uint8> Bytes;
	if (!LoadIntact(Current, Bytes))
	{
		// Ein defekter Stand darf keine gute Sicherung verdrängen.
		UE_LOG(LogSLCore, Warning, TEXT("%s war defekt und wird ersetzt, die Sicherungen bleiben"), *Current);
		return true;
	}

	// Von hinten nach vorn. Zwischen zwei Schritten fehlt immer höchstens eine Nummer, nie der jüngste Stand.
	for (int32 Index = BackupCount; Index >= 1; --Index)
	{
		const FString From = GetFileName(Slot, Index - 1);
		if (!Files.FileExists(*From))
		{
			continue;
		}
		if (!KeepGoing(1.0 - (1.0 - WriteShare) * Index / (BackupCount + 1)) || !Rename(From, GetFileName(Slot, Index)))
		{
			return false;
		}
	}
	return KeepGoing(1.0);
}

ESLSaveResult FSLSaveStore::Read(const FSLSaveSlot& Slot, FSLSaveData& OutData) const
{
	IFileManager& Files = IFileManager::Get();
	const FString Current = GetFileName(Slot);
	bool bFoundAny = false;
	for (int32 Index = 0; Index <= BackupCount; ++Index)
	{
		const FString FileName = GetFileName(Slot, Index);
		if (!Files.FileExists(*FileName))
		{
			continue;
		}
		bFoundAny = true;

		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *FileName, FILEREAD_Silent) || FSLSaveFile::Decode(Bytes, OutData) != ESLSaveResult::Ok)
		{
			UE_LOG(LogSLCore, Warning, TEXT("CRC-Fehler in %s, suche eine Sicherung"), *FileName);
			continue;
		}
		if (Index == 0)
		{
			return ESLSaveResult::Ok;
		}

		// Ersetzt den defekten Stand über eine Kopie, die Sicherung bleibt.
		const FString TempName = Folder / Slot.GetFileStem() + TEXT(".tmp");
		if (WriteTemp(TempName, Bytes, [](double) { return true; }) != ESLSaveResult::Ok || !Rename(TempName, Current))
		{
			UE_LOG(LogSLCore, Warning, TEXT("%s laesst sich nicht ersetzen, geladen wird trotzdem"), *Current);
		}
		UE_LOG(LogSLCore, Warning, TEXT("Spielstand %s kommt aus Sicherung %d"), *Slot.GetFileStem(), Index);
		return ESLSaveResult::Restored;
	}
	return bFoundAny ? ESLSaveResult::Damaged : ESLSaveResult::NotFound;
}

bool FSLSaveStore::ReadHeader(const FSLSaveSlot& Slot, FSLSaveHeader& OutHeader) const
{
	TArray<uint8> Bytes;
	return FFileHelper::LoadFileToArray(Bytes, *GetFileName(Slot), FILEREAD_Silent) && FSLSaveFile::DecodeHeader(Bytes, OutHeader);
}

FSLSaveSlot FSLSaveStore::FindOldestAuto(int32 AutoSlotCount) const
{
	FSLSaveSlot Oldest = FSLSaveSlot::Auto(1);
	FDateTime OldestTime = FDateTime::MaxValue();
	for (int32 Index = 1; Index <= AutoSlotCount; ++Index)
	{
		const FSLSaveSlot Slot = FSLSaveSlot::Auto(Index);
		FSLSaveHeader Header;
		if (!ReadHeader(Slot, Header))
		{
			return Slot;
		}
		if (Header.Time < OldestTime)
		{
			Oldest = Slot;
			OldestTime = Header.Time;
		}
	}
	return Oldest;
}
