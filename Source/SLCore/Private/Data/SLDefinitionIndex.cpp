#include "Data/SLDefinitionIndex.h"

#include "Data/SLIdRules.h"
#include "SLLog.h"

void FSLDefinitionIndex::Reset()
{
	Entries.Reset();
}

bool FSLDefinitionIndex::Add(const FPrimaryAssetId& AssetId, const FSoftObjectPath& Path)
{
	const FName Id = AssetId.PrimaryAssetName;
	const FString Problem = FSLIdRules::FindProblem(Id);
	if (!Problem.IsEmpty())
	{
		UE_LOG(LogSLCore, Error, TEXT("%s: %s"), *Path.ToString(), *Problem);
		return false;
	}
	if (const FEntry* const Existing = Entries.Find(Id))
	{
		UE_LOG(LogSLCore, Error, TEXT("ID %s ist doppelt: %s gilt, %s wird ignoriert"), *Id.ToString(), *Existing->Path.ToString(), *Path.ToString());
		return false;
	}
	Entries.Add(Id, FEntry{ AssetId, Path });
	return true;
}

FName FSLDefinitionIndex::Resolve(FName Id) const
{
	FName Current = Id;
	for (int32 Step = 0; Step <= FSLIdRules::MaxRedirects; ++Step)
	{
		if (Entries.Contains(Current))
		{
			return Current;
		}
		const FName* const Next = Redirects.Find(Current);
		if (Next == nullptr)
		{
			return NAME_None;
		}
		Current = *Next;
	}
	UE_LOG(LogSLCore, Error, TEXT("Weiterleitung ab %s endet nach %d Schritten nicht, vermutlich ein Kreis in DA_IdRedirects"), *Id.ToString(), FSLIdRules::MaxRedirects);
	return NAME_None;
}

TArray<FName> FSLDefinitionIndex::GetIds(const FPrimaryAssetType& Type) const
{
	TArray<FName> Ids;
	for (const TPair<FName, FEntry>& Entry : Entries)
	{
		if (Entry.Value.AssetId.PrimaryAssetType == Type)
		{
			Ids.Add(Entry.Key);
		}
	}
	return Ids;
}
