#include "Save/SLSaveFile.h"

#include "Compression/OodleDataCompression.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
	/** Hinter Kennung und CRC32 beginnt der geprüfte Teil. */
	constexpr int32 CheckedStart = 8;

	/** Mehr verspricht keine gültige Datei. Schützt vor riesigen Anforderungen aus einer defekten. */
	constexpr int64 MaxUnpackedBytes = 512 * 1024 * 1024;

	/** Schreibt Rohgröße, gepackte Größe und gepackte Bytes. */
	bool WritePacked(FArchive& Ar, const void* Data, int64 Size)
	{
		TArray64<uint8> Packed;
		int64 PackedSize = 0;
		if (Size > 0)
		{
			Packed.SetNumUninitialized(FOodleDataCompression::CompressedBufferSizeNeeded(Size));
			PackedSize = FOodleDataCompression::Compress(Packed.GetData(), Packed.Num(), Data, Size,
				FOodleDataCompression::ECompressor::Kraken, FOodleDataCompression::ECompressionLevel::Fast);
			if (PackedSize <= 0)
			{
				return false;
			}
		}
		Ar << Size << PackedSize;
		Ar.Serialize(Packed.GetData(), PackedSize);
		return true;
	}

	bool ReadPacked(FArchive& Ar, TArray64<uint8>& OutData)
	{
		int64 Size = 0;
		int64 PackedSize = 0;
		Ar << Size << PackedSize;
		if (Ar.IsError() || Size < 0 || Size > MaxUnpackedBytes || PackedSize < 0 || PackedSize > Ar.TotalSize() - Ar.Tell())
		{
			return false;
		}
		OutData.SetNumUninitialized(Size);
		if (Size == 0)
		{
			return true;
		}
		TArray64<uint8> Packed;
		Packed.SetNumUninitialized(PackedSize);
		Ar.Serialize(Packed.GetData(), PackedSize);
		return !Ar.IsError() && FOodleDataCompression::Decompress(OutData.GetData(), Size, Packed.GetData(), PackedSize);
	}

	/** Alles vom Kopf außer Kennung, CRC32 und Bild. Schreibt oder liest, je nach Archiv. */
	void SerializeHeader(FArchive& Ar, FSLSaveHeader& Header)
	{
		int64 Ticks = Header.Time.GetTicks();
		Ar << Header.Version << Ticks << Header.Map << Header.GameDay << Header.GameHour;
		if (Ar.IsLoading())
		{
			// Außerhalb dieses Bereichs prüft FDateTime mit check().
			Header.Time = FDateTime(FMath::Clamp(Ticks, FDateTime::MinValue().GetTicks(), FDateTime::MaxValue().GetTicks()));
		}
	}

	bool ReadStart(FArchive& Ar, FSLSaveHeader& OutHeader)
	{
		uint32 Magic = 0;
		Ar << Magic << OutHeader.Crc32;
		if (Ar.IsError() || Magic != FSLSaveHeader::Magic)
		{
			return false;
		}
		SerializeHeader(Ar, OutHeader);

		TArray64<uint8> Pixels;
		if (Ar.IsError() || !ReadPacked(Ar, Pixels) || Pixels.Num() % sizeof(FColor) != 0)
		{
			return false;
		}
		OutHeader.Preview.SetNumUninitialized(static_cast<int32>(Pixels.Num() / sizeof(FColor)));
		FMemory::Memcpy(OutHeader.Preview.GetData(), Pixels.GetData(), Pixels.Num());
		return true;
	}
}

TArray<uint8> FSLSaveFile::Encode(const FSLSaveData& Data)
{
	TArray<uint8> Raw;
	FMemoryWriter RawWriter(Raw);
	int32 BlockCount = Data.Blocks.Num();
	RawWriter << BlockCount;
	for (const FSLSaveBlock& Block : Data.Blocks)
	{
		RawWriter << const_cast<FSLSaveBlock&>(Block);
	}

	TArray<uint8> File;
	FMemoryWriter Writer(File);
	FSLSaveHeader Header = Data.Header;
	uint32 Magic = FSLSaveHeader::Magic;
	Header.Crc32 = 0;
	Writer << Magic << Header.Crc32;
	SerializeHeader(Writer, Header);
	if (!WritePacked(Writer, Header.Preview.GetData(), Header.Preview.NumBytes()) || !WritePacked(Writer, Raw.GetData(), Raw.Num()))
	{
		return TArray<uint8>();
	}

	Header.Crc32 = FCrc::MemCrc32(File.GetData() + CheckedStart, File.Num() - CheckedStart);
	Writer.Seek(sizeof(Magic));
	Writer << Header.Crc32;
	return File;
}

bool FSLSaveFile::IsIntact(const TArray<uint8>& File)
{
	if (File.Num() <= CheckedStart)
	{
		return false;
	}
	FMemoryReader Reader(File);
	uint32 Magic = 0;
	uint32 Crc32 = 0;
	Reader << Magic << Crc32;
	return Magic == FSLSaveHeader::Magic && Crc32 == FCrc::MemCrc32(File.GetData() + CheckedStart, File.Num() - CheckedStart);
}

ESLSaveResult FSLSaveFile::Decode(const TArray<uint8>& File, FSLSaveData& OutData)
{
	if (!IsIntact(File))
	{
		return ESLSaveResult::Damaged;
	}
	FMemoryReader Reader(File);
	TArray64<uint8> Raw;
	if (!ReadStart(Reader, OutData.Header) || !ReadPacked(Reader, Raw))
	{
		return ESLSaveResult::Damaged;
	}

	FMemoryReaderView RawReader(MakeMemoryView(Raw));
	int32 BlockCount = 0;
	RawReader << BlockCount;
	OutData.Blocks.Reset();
	for (int32 Index = 0; Index < BlockCount && !RawReader.IsError(); ++Index)
	{
		RawReader << OutData.Blocks.AddDefaulted_GetRef();
	}
	return RawReader.IsError() ? ESLSaveResult::Damaged : ESLSaveResult::Ok;
}

bool FSLSaveFile::DecodeHeader(const TArray<uint8>& File, FSLSaveHeader& OutHeader)
{
	FMemoryReader Reader(File);
	return ReadStart(Reader, OutHeader);
}
