// Objekt mit vielen Arten von Werten für die Tests des Speichersystems (Modul 004).

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSaveable.h"
#include "UObject/Object.h"

#include "SLTestSaveable.generated.h"

UCLASS(Transient)
class USLTestSaveable final : public UObject, public ISLSaveable
{
	GENERATED_BODY()

public:
	/** Eindeutige Werte aus einer Zahl. */
	void Fill(int32 Seed)
	{
		FRandomStream Random(Seed);
		Count = Seed * 7 - 3;
		Hours = Random.FRandRange(0.0, 1.0e6) + 1.0 / 3.0;
		Share = Random.FRand();
		Place = FVector(Random.FRandRange(-1.0e6, 1.0e6), Random.FRandRange(-1.0e6, 1.0e6), Random.FRandRange(-1.0e4, 1.0e4));
		Guid = FGuid::NewGuid();
		Id = FName(*FString::Printf(TEXT("Item.Test_%d"), Seed));
		Note = FString::Printf(TEXT("Gr\u00FC\u00DFe Nr. %d"), Seed);
		bOpen = Seed % 2 == 0;
		Numbers.Reset();
		for (int32 Index = 0; Index < Seed % 40; ++Index)
		{
			Numbers.Add(Random.RandRange(-1000, 1000));
		}
	}

	bool HasSameValues(const USLTestSaveable& Other) const
	{
		return Count == Other.Count && Hours == Other.Hours && Share == Other.Share && Place == Other.Place && Guid == Other.Guid
			&& Id == Other.Id && Note.Equals(Other.Note, ESearchCase::CaseSensitive) && bOpen == Other.bOpen && Numbers == Other.Numbers;
	}

	virtual FName GetSaveId() const override { return SaveId; }

	virtual void WriteSave(FArchive& Ar) override
	{
		Ar << Count << Hours << Share << Place << Guid << Id << Note << bOpen << Numbers;
		if (bWritePointer)
		{
			UObject* Self = this;
			Ar << Self;
		}
	}

	virtual void ReadSave(FArchive& Ar, int32 Version) override
	{
		LoadedVersion = Version;
		Ar << Count << Hours << Share << Place << Guid << Id << Note << bOpen << Numbers;
		if (LoadOrder != nullptr)
		{
			LoadOrder->Add(SaveId);
		}
	}

	FName SaveId = TEXT("Test");
	int32 Count = 0;
	double Hours = 0.0;
	float Share = 0.0f;
	FVector Place = FVector::ZeroVector;
	FGuid Guid;
	FName Id;
	FString Note;
	bool bOpen = false;
	TArray<int32> Numbers;

	/** Macht verbotenerweise einen Zeiger in den Block. */
	bool bWritePointer = false;

	int32 LoadedVersion = 0;

	/** Liste des Tests, in die sich jedes Objekt beim Laden einträgt. */
	TArray<FName>* LoadOrder = nullptr;
};
