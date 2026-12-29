// Quadratische Karte, die mit der Kamera wandert, ohne dass beim Wandern etwas verschoben wird.
//
// Jede Stelle der Welt hat darin immer denselben Bildpunkt (Weltort modulo Kantenlänge). Nur Streifen, die neu ins Quadrat
// kommen, werden geleert. Im Material reicht deshalb frac(Weltort / Kantenlänge) mit umlaufender Textur.

#pragma once

#include "CoreMinimal.h"

template <typename PixelType>
class TSLWanderMap
{
public:
	/** InPixelCount muss eine Zweierpotenz sein. Empty steht überall, wo noch nichts eingetragen ist. */
	TSLWanderMap(int32 InPixelCount, double InSizeCm, PixelType InEmpty)
		: PixelCount(InPixelCount), SizeCm(FMath::Max(InSizeCm, 1.0)), CellCm(SizeCm / InPixelCount), Empty(InEmpty)
	{
		checkf(FMath::IsPowerOfTwo(InPixelCount), TEXT("Eine wandernde Karte braucht eine Zweierpotenz, nicht %d"), InPixelCount);
		Pixels.Init(Empty, PixelCount * PixelCount);
		// Die Textur auf der Grafikkarte hat noch keinen Inhalt.
		Changes.Add(FIntRect(0, 0, PixelCount, PixelCount));
	}

	/** Verschiebt das Quadrat. Liefert die Zellen der Welt, die neu hineingekommen und leer sind. */
	TArray<FIntRect> MoveTo(const FVector2D& NewCenter)
	{
		const FIntRect Before = GetWindow();
		Center = NewCenter;
		const FIntRect After = GetWindow();
		TArray<FIntRect> Fresh;
		const FIntPoint Shift = After.Min - Before.Min;
		if (Shift == FIntPoint::ZeroValue)
		{
			return Fresh;
		}
		if (FMath::Abs(Shift.X) >= PixelCount || FMath::Abs(Shift.Y) >= PixelCount)
		{
			Fresh.Add(After);
		}
		else
		{
			// Erst die neuen Spalten in voller Höhe, dann die neuen Zeilen.
			if (Shift.X != 0)
			{
				const int32 From = Shift.X > 0 ? Before.Max.X : After.Min.X;
				Fresh.Add(FIntRect(From, After.Min.Y, From + FMath::Abs(Shift.X), After.Max.Y));
			}
			if (Shift.Y != 0)
			{
				const int32 From = Shift.Y > 0 ? Before.Max.Y : After.Min.Y;
				Fresh.Add(FIntRect(After.Min.X, From, After.Max.X, From + FMath::Abs(Shift.Y)));
			}
		}
		for (const FIntRect& Cells : Fresh)
		{
			Fill(Cells, Empty);
		}
		return Fresh;
	}

	/** Setzt alle Zellen eines Rechtecks der Welt. Es muss im Quadrat liegen. */
	void Fill(const FIntRect& Cells, PixelType Value)
	{
		for (int32 Y = Cells.Min.Y; Y < Cells.Max.Y; ++Y)
		{
			for (int32 X = Cells.Min.X; X < Cells.Max.X; ++X)
			{
				Pixels[GetIndex(X, Y)] = Value;
			}
		}
		AddChange(Cells);
	}

	/** Nummer der Zelle in der Welt, noch nicht umgebrochen. */
	FIntPoint GetCell(const FVector2D& Place) const
	{
		return FIntPoint(FMath::FloorToInt32(Place.X / CellCm), FMath::FloorToInt32(Place.Y / CellCm));
	}

	FVector2D GetCellCenter(const FIntPoint& Cell) const { return FVector2D((Cell.X + 0.5) * CellCm, (Cell.Y + 0.5) * CellCm); }

	/** Zellen, die das Quadrat gerade abdeckt. Max gehört nicht mehr dazu. */
	FIntRect GetWindow() const
	{
		const FIntPoint Low = GetCell(Center) - FIntPoint(PixelCount / 2, PixelCount / 2);
		return FIntRect(Low, Low + FIntPoint(PixelCount, PixelCount));
	}

	/** Zelle der Welt. Nur für Zellen im Quadrat, sonst antwortet die Zelle auf der anderen Seite. */
	const PixelType& At(const FIntPoint& Cell) const { return Pixels[GetIndex(Cell.X, Cell.Y)]; }
	PixelType& At(const FIntPoint& Cell) { return Pixels[GetIndex(Cell.X, Cell.Y)]; }

	/** Außerhalb des Quadrats Empty. */
	PixelType Find(const FIntPoint& Cell) const { return GetWindow().Contains(Cell) ? At(Cell) : Empty; }

	/** Merkt sich ein Rechteck der Welt für TakeChanges, am Rand des Bildes in bis zu vier Teilen. */
	void AddChange(const FIntRect& Cells)
	{
		for (int32 Top = Cells.Min.Y; Top < Cells.Max.Y;)
		{
			const int32 Height = FMath::Min(Cells.Max.Y - Top, PixelCount - Wrap(Top));
			for (int32 Left = Cells.Min.X; Left < Cells.Max.X;)
			{
				const int32 Width = FMath::Min(Cells.Max.X - Left, PixelCount - Wrap(Left));
				const FIntPoint Low(Wrap(Left), Wrap(Top));
				Changes.Add(FIntRect(Low, Low + FIntPoint(Width, Height)));
				Left += Width;
			}
			Top += Height;
		}
	}

	/** Eine ganze Zeile des Bildes, für Rechnungen über die ganze Karte. Danach AddRowChange aufrufen. */
	TArrayView<PixelType> GetRow(int32 PixelRow) { return MakeArrayView(Pixels.GetData() + PixelRow * PixelCount, PixelCount); }

	/** Aufeinanderfolgende Zeilen werden ein einziges Rechteck. */
	void AddRowChange(int32 PixelRow)
	{
		if (!Changes.IsEmpty() && Changes.Last().Min.X == 0 && Changes.Last().Max == FIntPoint(PixelCount, PixelRow))
		{
			++Changes.Last().Max.Y;
			return;
		}
		Changes.Add(FIntRect(0, PixelRow, PixelCount, PixelRow + 1));
	}

	/** Geänderte Rechtecke seit dem letzten Aufruf, in Bildpunkten. Max gehört nicht mehr dazu. */
	TArray<FIntRect> TakeChanges()
	{
		// Ab so vielen Rechtecken ist ein ganzes Bild billiger.
		constexpr int32 MaxChangeCount = 256;
		if (Changes.Num() > MaxChangeCount)
		{
			Changes = { FIntRect(0, 0, PixelCount, PixelCount) };
		}
		TArray<FIntRect> Taken = MoveTemp(Changes);
		Changes.Reset();
		return Taken;
	}

	/** Zeilenweise, so wie sie in der Textur liegen. */
	const TArray<PixelType>& GetPixels() const { return Pixels; }
	FVector2D GetCenter() const { return Center; }
	double GetSizeCm() const { return SizeCm; }
	double GetCellCm() const { return CellCm; }
	int32 GetPixelCount() const { return PixelCount; }

private:
	int32 Wrap(int32 Cell) const { return Cell & (PixelCount - 1); }
	int32 GetIndex(int32 X, int32 Y) const { return Wrap(Y) * PixelCount + Wrap(X); }

	int32 PixelCount;
	double SizeCm;
	double CellCm;
	PixelType Empty;
	FVector2D Center = FVector2D::ZeroVector;
	TArray<PixelType> Pixels;
	TArray<FIntRect> Changes;
};
