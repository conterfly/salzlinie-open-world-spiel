#include "Debug/SLZipWriter.h"

#include "Containers/StringConv.h"
#include "Misc/Crc.h"

namespace
{
	constexpr uint32 LocalSignature = 0x04034b50;
	constexpr uint32 DirectorySignature = 0x02014b50;
	constexpr uint32 EndSignature = 0x06054b50;

	/** ZIP 2.0, Dateien ohne Kompression. */
	constexpr uint16 ZipVersion = 20;
	constexpr uint16 StoredMethod = 0;

	/** Namen sind UTF-8. */
	constexpr uint16 Utf8Flag = 1 << 11;
}

FSLZipWriter::FSLZipWriter(const FDateTime& InTime)
	: DosTime(static_cast<uint16>(InTime.GetHour() << 11 | InTime.GetMinute() << 5 | InTime.GetSecond() / 2))
	, DosDate(static_cast<uint16>(FMath::Max(0, InTime.GetYear() - 1980) << 9 | InTime.GetMonth() << 5 | InTime.GetDay()))
{
}

void FSLZipWriter::Add(const FString& Name, TConstArrayView<uint8> Data)
{
	FEntry& Entry = Entries.AddDefaulted_GetRef();
	const FTCHARToUTF8 NameUtf8(*Name);
	Entry.Name.Append(reinterpret_cast<const uint8*>(NameUtf8.Get()), NameUtf8.Length());
	Entry.Crc = FCrc::MemCrc32(Data.GetData(), Data.Num());
	Entry.Size = static_cast<uint32>(Data.Num());
	Entry.Offset = static_cast<uint32>(Bytes.Num());

	Write32(LocalSignature);
	WriteCommon(Entry);
	Bytes.Append(Entry.Name);
	Bytes.Append(Data.GetData(), Data.Num());
}

void FSLZipWriter::AddText(const FString& Name, const FString& Text)
{
	const FTCHARToUTF8 TextUtf8(*Text);
	TArray<uint8> Data = { 0xEF, 0xBB, 0xBF };
	Data.Append(reinterpret_cast<const uint8*>(TextUtf8.Get()), TextUtf8.Length());
	Add(Name, Data);
}

TArray<uint8> FSLZipWriter::Finish()
{
	const uint32 DirectoryOffset = static_cast<uint32>(Bytes.Num());
	for (const FEntry& Entry : Entries)
	{
		Write32(DirectorySignature);
		Write16(ZipVersion);
		WriteCommon(Entry);
		// Kommentar, Datenträger, Merkmale
		Write16(0);
		Write16(0);
		Write16(0);
		Write32(0);
		Write32(Entry.Offset);
		Bytes.Append(Entry.Name);
	}
	const uint32 DirectorySize = static_cast<uint32>(Bytes.Num()) - DirectoryOffset;
	const uint16 Count = static_cast<uint16>(Entries.Num());
	Write32(EndSignature);
	Write16(0);
	Write16(0);
	Write16(Count);
	Write16(Count);
	Write32(DirectorySize);
	Write32(DirectoryOffset);
	Write16(0);
	Entries.Reset();
	return MoveTemp(Bytes);
}

void FSLZipWriter::WriteCommon(const FEntry& Entry)
{
	Write16(ZipVersion);
	Write16(Utf8Flag);
	Write16(StoredMethod);
	Write16(DosTime);
	Write16(DosDate);
	Write32(Entry.Crc);
	Write32(Entry.Size);
	Write32(Entry.Size);
	Write16(static_cast<uint16>(Entry.Name.Num()));
	// Zusatzfeld
	Write16(0);
}

void FSLZipWriter::Write16(uint16 Value)
{
	Bytes.Add(static_cast<uint8>(Value & 0xFF));
	Bytes.Add(static_cast<uint8>(Value >> 8));
}

void FSLZipWriter::Write32(uint32 Value)
{
	Write16(static_cast<uint16>(Value & 0xFFFF));
	Write16(static_cast<uint16>(Value >> 16));
}
