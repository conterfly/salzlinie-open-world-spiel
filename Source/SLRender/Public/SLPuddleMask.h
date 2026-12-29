// Senken eines Stücks Straße oder Platz, 128 x 128 m mit 25 cm Auflösung. Entsteht im Editor (USLPuddleTool), im Spiel nur gelesen.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLPuddleMask.generated.h"

/** Fast überall steht 0, deshalb liegen die Tiefen als „so oft dieser Wert“ gepackt. Eine Kachel braucht so ein paar KB statt 256. */
UCLASS()
class SLRENDER_API USLPuddleMask final : public UObject
{
	GENERATED_BODY()

public:
	/** Zellen je Seite. */
	static constexpr int32 CellCount = 512;
	static constexpr double CellCm = 25.0;
	static constexpr double SizeCm = CellCount * CellCm;

	/** Eine Stufe der gespeicherten Tiefe. Die tiefste ist 5,1 cm. */
	static constexpr double DepthStepCm = 0.02;

	/** Kachel, in der eine Zelle der Welt liegt. */
	static FIntPoint GetTile(const FIntPoint& WorldCell);

	static uint8 ToByte(double DepthCm);

	/** Depths zeilenweise, CellCount * CellCount Werte. */
	void Pack(const FIntPoint& NewTile, TConstArrayView<uint8> Depths);

	/** Werte einer Zeile von Column bis Column + Out.Num(). false, wenn die Daten beschädigt sind. */
	bool ReadRow(int32 Row, int32 Column, TArrayView<uint8> Out) const;

	FIntPoint GetTile() const { return Tile; }
	bool IsEmpty() const { return Runs.IsEmpty(); }
	int32 GetByteCount() const { return static_cast<int32>(Runs.Num() + RowStarts.Num() * sizeof(int32)); }

private:
	/** Nummer der Kachel in der Welt. */
	UPROPERTY()
	FIntPoint Tile = FIntPoint::ZeroValue;

	/** Abwechselnd Anzahl (1 bis 255) und Tiefe in Stufen. */
	UPROPERTY()
	TArray<uint8> Runs;

	/** Stelle in Runs, an der jede Zeile beginnt. Der letzte Eintrag ist das Ende. */
	UPROPERTY()
	TArray<int32> RowStarts;
};
