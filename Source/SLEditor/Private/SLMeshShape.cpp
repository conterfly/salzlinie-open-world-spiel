#include "SLMeshShape.h"

#include "Algo/Reverse.h"

namespace
{
	/** Punkte, die sich weniger unterscheiden, sind derselbe Punkt. */
	constexpr double WeldCm = 0.01;

	/** Doppelte Fläche des kleinsten erlaubten Dreiecks. */
	constexpr double MinCrossCm2 = 0.01;
}

const FName FSLMeshShape::GlassSlot = TEXT("Glass");

int32 FSLMeshShape::AddPoint(const FVector& Point)
{
	const FIntVector Cell(FMath::RoundToInt32(Point.X / WeldCm), FMath::RoundToInt32(Point.Y / WeldCm), FMath::RoundToInt32(Point.Z / WeldCm));
	if (const int32* const Known = PointsByCell.Find(Cell))
	{
		return *Known;
	}
	const int32 Index = Points.Add(Point);
	PointsByCell.Add(Cell, Index);
	return Index;
}

FVector FSLMeshShape::GetNormal(TConstArrayView<FVector> Polygon)
{
	// Summe über alle Ecken, damit Punkte auf einer Geraden nicht stören.
	FVector Sum = FVector::ZeroVector;
	for (int32 Index = 0; Index < Polygon.Num(); ++Index)
	{
		const FVector& Current = Polygon[Index];
		const FVector& Next = Polygon[(Index + 1) % Polygon.Num()];
		Sum += FVector::CrossProduct(Next - Polygon[0], Current - Polygon[0]);
	}
	return Sum.GetSafeNormal();
}

void FSLMeshShape::AddFace(TConstArrayView<FVector> Corners, const FVector& Outward, FName Slot)
{
	FFace Face;
	Face.Slot = Slot;
	TArray<FVector> Used;
	for (const FVector& Corner : Corners)
	{
		// An spitzen Enden fallen Ecken zusammen, aus dem Viereck wird dann ein Dreieck.
		const int32 Point = AddPoint(Corner);
		if (!Face.Corners.Contains(Point))
		{
			Face.Corners.Add(Point);
			Used.Add(Points[Point]);
		}
	}
	Face.Normal = GetNormal(Used);
	if (Face.Corners.Num() < 3 || Face.Normal.IsZero())
	{
		return;
	}
	if (FVector::DotProduct(Face.Normal, Outward) < 0.0)
	{
		Algo::Reverse(Face.Corners);
		Face.Normal = -Face.Normal;
	}
	if (Painter)
	{
		for (const int32 Corner : Face.Corners)
		{
			Face.Colors.Add(Painter(Points[Corner]));
		}
	}
	Faces.Add(MoveTemp(Face));
}

void FSLMeshShape::AddLoft(TConstArrayView<FVector> Start, TConstArrayView<FVector> End, FName SideSlot, FName StartSlot, FName EndSlot)
{
	if (!ensureMsgf(Start.Num() == End.Num() && Start.Num() >= 3, TEXT("Zwei Vielecke mit gleich vielen Ecken noetig, nicht %d und %d"), Start.Num(), End.Num()))
	{
		return;
	}

	FVector Axis = FVector::ZeroVector;
	for (int32 Index = 0; Index < Start.Num(); ++Index)
	{
		Axis += End[Index] - Start[Index];
	}
	const FVector StartNormal = GetNormal(Start);
	const double Turn = FVector::DotProduct(StartNormal, Axis) < 0.0 ? 1.0 : -1.0;
	if (StartSlot != NAME_None)
	{
		AddFace(Start, StartNormal * Turn, StartSlot);
	}
	if (EndSlot != NAME_None)
	{
		AddFace(End, StartNormal * -Turn, EndSlot);
	}
	for (int32 Index = 0; Index < Start.Num(); ++Index)
	{
		const int32 Next = (Index + 1) % Start.Num();
		// Der Umlaufsinn legt fest, auf welcher Seite einer Kante außen ist. Das gilt auch bei einspringenden Ecken.
		const FVector Inward = FVector::CrossProduct(Start[Next] - Start[Index], StartNormal);
		AddFace({ Start[Index], Start[Next], End[Next], End[Index] }, -Inward, SideSlot);
	}
}

void FSLMeshShape::AddBox(const FBox& Box, FName Slot)
{
	const FVector& Min = Box.Min;
	const FVector& Max = Box.Max;
	const FVector Bottom[] = { FVector(Min.X, Min.Y, Min.Z), FVector(Max.X, Min.Y, Min.Z), FVector(Max.X, Max.Y, Min.Z), FVector(Min.X, Max.Y, Min.Z) };
	const FVector Top[] = { FVector(Min.X, Min.Y, Max.Z), FVector(Max.X, Min.Y, Max.Z), FVector(Max.X, Max.Y, Max.Z), FVector(Min.X, Max.Y, Max.Z) };
	AddLoft(Bottom, Top, Slot);
}

void FSLMeshShape::AddHull(const FBox& Box)
{
	TArray<FVector>& Hull = Hulls.AddDefaulted_GetRef();
	for (int32 Corner = 0; Corner < 8; ++Corner)
	{
		Hull.Add(FVector((Corner & 1) != 0 ? Box.Max.X : Box.Min.X, (Corner & 2) != 0 ? Box.Max.Y : Box.Min.Y, (Corner & 4) != 0 ? Box.Max.Z : Box.Min.Z));
	}
}

TArray<FVector> FSLMeshShape::GetCornerNormals() const
{
	TArray<TArray<int32>> FacesByPoint;
	FacesByPoint.SetNum(SmoothDeg > 0.0 ? Points.Num() : 0);
	if (SmoothDeg > 0.0)
	{
		for (int32 Face = 0; Face < Faces.Num(); ++Face)
		{
			for (const int32 Point : Faces[Face].Corners)
			{
				FacesByPoint[Point].Add(Face);
			}
		}
	}
	const double MinDot = FMath::Cos(FMath::DegreesToRadians(SmoothDeg));
	TArray<FVector> Normals;
	for (const FFace& Face : Faces)
	{
		for (const int32 Point : Face.Corners)
		{
			FVector Sum = Face.Normal;
			if (SmoothDeg > 0.0)
			{
				Sum = FVector::ZeroVector;
				for (const int32 Other : FacesByPoint[Point])
				{
					Sum += FVector::DotProduct(Faces[Other].Normal, Face.Normal) >= MinDot ? Faces[Other].Normal : FVector::ZeroVector;
				}
			}
			Normals.Add(Sum.GetSafeNormal());
		}
	}
	return Normals;
}

FVector2D FSLMeshShape::GetUv(const FVector& Point, const FFace& Face)
{
	if (Face.Slot == GlassSlot)
	{
		// Lage im Zimmer: rechts und oben ab der linken unteren Ecke des Bauteils.
		return FVector2D(Point.X, Point.Z) / 100.0;
	}
	// Waagerecht an der Fläche entlang, senkrecht dazu nach unten. So passt die Größe auch auf Schrägen.
	const bool bLevel = FMath::Abs(Face.Normal.Z) > 0.99;
	const FVector Right = bLevel ? FVector::ForwardVector : FVector::CrossProduct(Face.Normal, FVector::UpVector).GetSafeNormal();
	const FVector Up = bLevel ? -FVector::RightVector : FVector::CrossProduct(Right, Face.Normal);
	return FVector2D(FVector::DotProduct(Point, Right), -FVector::DotProduct(Point, Up)) / 100.0;
}

TArray<FSLMeshShape::FTriangle> FSLMeshShape::Triangulate(const FFace& Face) const
{
	const int32 Count = Face.Corners.Num();
	for (int32 Apex = 0; Apex < Count; ++Apex)
	{
		TArray<FTriangle> Triangles;
		for (int32 Step = 1; Step + 1 < Count; ++Step)
		{
			const int32 Second = (Apex + Step) % Count;
			const int32 Third = (Apex + Step + 1) % Count;
			const FVector& Origin = Points[Face.Corners[Apex]];
			const FVector Cross = FVector::CrossProduct(Points[Face.Corners[Third]] - Origin, Points[Face.Corners[Second]] - Origin);
			if (FVector::DotProduct(Cross, Face.Normal) < MinCrossCm2)
			{
				break;
			}
			Triangles.Add(FTriangle(Apex, Second, Third));
		}
		if (Triangles.Num() == Count - 2)
		{
			return Triangles;
		}
	}
	return {};
}

TArray<FName> FSLMeshShape::GetSlots() const
{
	TArray<FName> Slots;
	for (const FFace& Face : Faces)
	{
		Slots.AddUnique(Face.Slot);
	}
	return Slots;
}

TArray<FString> FSLMeshShape::FindProblems() const
{
	TArray<FString> Problems;
	// Jede Kante muss gleich oft in beiden Richtungen vorkommen, sonst fehlt eine Fläche oder eine zeigt nach innen.
	TMap<TPair<int32, int32>, int32> Balance;
	for (const FFace& Face : Faces)
	{
		if (Triangulate(Face).IsEmpty())
		{
			Problems.Add(FString::Printf(TEXT("Flaeche mit %d Ecken bei %s ist nicht zerlegbar"), Face.Corners.Num(), *Points[Face.Corners[0]].ToString()));
		}
		for (int32 Index = 0; Index < Face.Corners.Num(); ++Index)
		{
			const int32 From = Face.Corners[Index];
			const int32 To = Face.Corners[(Index + 1) % Face.Corners.Num()];
			Balance.FindOrAdd(TPair<int32, int32>(FMath::Min(From, To), FMath::Max(From, To))) += From < To ? 1 : -1;
		}
	}
	for (const TPair<TPair<int32, int32>, int32>& Edge : Balance)
	{
		if (Edge.Value != 0)
		{
			Problems.Add(FString::Printf(TEXT("Offene Kante von %s nach %s"), *Points[Edge.Key.Key].ToString(), *Points[Edge.Key.Value].ToString()));
		}
	}
	return Problems;
}

TArray<FVector> FSLMeshShape::Inset(TConstArrayView<FVector> Polygon, double InsetCm)
{
	const FVector Normal = GetNormal(Polygon);
	TArray<FVector> Result;
	for (int32 Index = 0; Index < Polygon.Num(); ++Index)
	{
		const FVector& Corner = Polygon[Index];
		const FVector In = (Corner - Polygon[(Index + Polygon.Num() - 1) % Polygon.Num()]).GetSafeNormal();
		const FVector Out = (Polygon[(Index + 1) % Polygon.Num()] - Corner).GetSafeNormal();
		// Nach innen zeigende Senkrechte beider Kanten. Ihr Schnittpunkt liegt auf der Winkelhalbierenden.
		const FVector InSide = FVector::CrossProduct(In, Normal);
		const FVector OutSide = FVector::CrossProduct(Out, Normal);
		Result.Add(Corner + (InSide + OutSide) * (InsetCm / (1.0 + FVector::DotProduct(InSide, OutSide))));
	}
	return Result;
}
