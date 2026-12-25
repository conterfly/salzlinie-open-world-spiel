// Verzeichnis aller Definitionen: ID zu Asset, mit Weiterleitung umbenannter IDs.

#pragma once

#include "CoreMinimal.h"
#include "UObject/PrimaryAssetId.h"
#include "UObject/SoftObjectPath.h"

class SLCORE_API FSLDefinitionIndex
{
public:
	struct FEntry
	{
		/** Der Name darin ist die ID. */
		FPrimaryAssetId AssetId;
		FSoftObjectPath Path;
	};

	/** Leert das Verzeichnis, die Weiterleitungen bleiben. */
	void Reset();

	/** false mit Log-Meldung, wenn die ID ungültig oder schon vergeben ist. Der erste Eintrag bleibt. */
	bool Add(const FPrimaryAssetId& AssetId, const FSoftObjectPath& Path);

	void SetRedirects(const TMap<FName, FName>& InRedirects) { Redirects = InRedirects; }

	/** Aktuelle ID zu einer aktuellen oder früheren ID. NAME_None, wenn es sie nicht gibt. */
	FName Resolve(FName Id) const;

	/** Nur aktuelle IDs, ohne Weiterleitung. */
	const FEntry* Find(FName Id) const { return Entries.Find(Id); }

	/** Alle IDs einer Klasse. */
	TArray<FName> GetIds(const FPrimaryAssetType& Type) const;

	int32 Num() const { return Entries.Num(); }

private:
	TMap<FName, FEntry> Entries;
	TMap<FName, FName> Redirects;
};
