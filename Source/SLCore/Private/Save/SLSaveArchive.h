// Archive, die Zeiger ablehnen. Ein Zeiger im Spielstand zeigt nach dem Neustart ins Leere, erlaubt sind nur IDs und FGuid.

#pragma once

#include "CoreMinimal.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SLLog.h"

/** Gilt fürs Schreiben (FMemoryWriter) und Lesen (FMemoryReader). Jeder Zeiger setzt den Fehlerzustand. */
template <typename BaseType>
class TSLSaveArchive final : public BaseType
{
public:
	template <typename BytesType>
	TSLSaveArchive(BytesType& Bytes, FName InSaveId)
		: BaseType(Bytes, /*bIsPersistent*/ true)
		, SaveId(InSaveId)
	{
		this->ArIsSaveGame = true;
	}

	using BaseType::operator<<;

	virtual FArchive& operator<<(UObject*& Value) override { return Refuse(); }
	virtual FArchive& operator<<(FObjectPtr& Value) override { return Refuse(); }
	virtual FArchive& operator<<(FWeakObjectPtr& Value) override { return Refuse(); }
	virtual FArchive& operator<<(FLazyObjectPtr& Value) override { return Refuse(); }
	virtual FArchive& operator<<(FSoftObjectPtr& Value) override { return Refuse(); }
	virtual FArchive& operator<<(FSoftObjectPath& Value) override { return Refuse(); }

private:
	FArchive& Refuse()
	{
		UE_LOG(LogSLCore, Error, TEXT("Block %s will einen Zeiger speichern. Erlaubt sind nur IDs aus Modul 006 und FGuid"), *SaveId.ToString());
		this->SetError();
		return *this;
	}

	FName SaveId;
};

using FSLSaveWriter = TSLSaveArchive<FMemoryWriter>;
using FSLSaveReader = TSLSaveArchive<FMemoryReader>;
