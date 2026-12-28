#include "SLPlantMesh.h"

namespace
{
	/** Kantenlänge der Flächen auf dicker Rinde. Fein genug, dass Risse in der Form liegen und nicht nur in der Textur. */
	constexpr double BarkStepCm = 3.2;

	/** Dünner lohnt keine Form der Rinde mehr. */
	constexpr double ReliefRadiusCm = 3.0;

	/** Ab dieser Höhe sieht niemand mehr die Risse in der Rinde, die Flächen werden nach oben größer. */
	constexpr double FineBarkTopCm = 350.0;
	constexpr double BarkGrowthCm = 450.0;
	constexpr double MaxBarkGrowth = 5.0;

	double GetCoarseness(double PlaceZ)
	{
		return FMath::Clamp(1.0 + (PlaceZ - FineBarkTopCm) / BarkGrowthCm, 1.0, MaxBarkGrowth);
	}

	int32 GetCornerCount(double RadiusCm, double PlaceZ)
	{
		const double Coarseness = GetCoarseness(PlaceZ);
		if (RadiusCm < 0.35 * Coarseness)
		{
			return 3;
		}
		if (RadiusCm < 0.8 * Coarseness)
		{
			return 4;
		}
		return FMath::Clamp(FMath::RoundToInt32(UE_DOUBLE_TWO_PI * RadiusCm / (BarkStepCm * Coarseness)), 5, 96);
	}

	uint8 ToByte(double Value01)
	{
		return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value01, 0.0, 1.0) * 255.0));
	}

	/** Ein Ring im Mesh. Die erste Ecke steht doppelt, dort beginnt die Textur neu. */
	struct FRing
	{
		int32 First = 0;
		int32 CornerCount = 0;
	};

	/** Verbindet zwei Ringe, auch mit verschieden vielen Ecken. */
	void Stitch(FSLPlantMesh& Mesh, const FRing& From, const FRing& To, int32 Slot)
	{
		int32 A = 0;
		int32 B = 0;
		while (A < From.CornerCount || B < To.CornerCount)
		{
			const bool bStepFrom = B >= To.CornerCount || (A < From.CornerCount && (A + 1.0) / From.CornerCount <= (B + 1.0) / To.CornerCount);
			const int32 First = From.First + A;
			const int32 Second = To.First + B;
			const int32 Third = bStepFrom ? First + 1 : Second + 1;
			const FVector3f Outward = Mesh.Vertices[First].Normal + Mesh.Vertices[Second].Normal + Mesh.Vertices[Third].Normal;
			Mesh.AddTriangle(First, Second, Third, Outward, Slot);
			(bStepFrom ? A : B) += 1;
		}
	}
}

int32 FSLPlantMesh::GetSlot(FName Name)
{
	return Slots.AddUnique(Name);
}

void FSLPlantMesh::AddTriangle(int32 A, int32 B, int32 C, const FVector3f& Outward, int32 Slot)
{
	const FVector3f& Corner = Vertices[A].Place;
	const FVector3f Cross = FVector3f::CrossProduct(Vertices[C].Place - Corner, Vertices[B].Place - Corner);
	if (Cross.SizeSquared() <= UE_SMALL_NUMBER * UE_SMALL_NUMBER)
	{
		return;
	}
	const bool bFacesOut = FVector3f::DotProduct(Cross, Outward) >= 0.0f;
	Triangles.Add({ bFacesOut ? FIntVector(A, B, C) : FIntVector(A, C, B), Slot });
}

void FSLPlantMesh::AddHull(const FBox& Box)
{
	TArray<FVector>& Hull = Hulls.AddDefaulted_GetRef();
	for (int32 Corner = 0; Corner < 8; ++Corner)
	{
		Hull.Add(FVector((Corner & 1) != 0 ? Box.Max.X : Box.Min.X, (Corner & 2) != 0 ? Box.Max.Y : Box.Min.Y, (Corner & 4) != 0 ? Box.Max.Z : Box.Min.Z));
	}
}

void FSLPlantMesh::AddColumnHull(const FVector& Bottom, const FVector& Top, double RadiusCm)
{
	constexpr int32 CornerCount = 8;
	TArray<FVector>& Hull = Hulls.AddDefaulted_GetRef();
	for (const FVector& Center : { Bottom, Top })
	{
		for (int32 Corner = 0; Corner < CornerCount; ++Corner)
		{
			const double AngleRad = UE_DOUBLE_TWO_PI * Corner / CornerCount;
			Hull.Add(Center + FVector(RadiusCm * FMath::Cos(AngleRad), RadiusCm * FMath::Sin(AngleRad), 0.0));
		}
	}
}

FBox FSLPlantMesh::GetBounds() const
{
	FBox Bounds(ForceInit);
	for (const FSLPlantVertex& Vertex : Vertices)
	{
		Bounds += FVector(Vertex.Place);
	}
	return Bounds;
}

void FSLPlantMesh::DropEmptySlots()
{
	TArray<int32> NewSlots;
	NewSlots.Init(INDEX_NONE, Slots.Num());
	TArray<FName> Used;
	for (FTriangle& Triangle : Triangles)
	{
		int32& NewSlot = NewSlots[Triangle.Slot];
		if (NewSlot == INDEX_NONE)
		{
			NewSlot = Used.Add(Slots[Triangle.Slot]);
		}
		Triangle.Slot = NewSlot;
	}
	Slots = MoveTemp(Used);
}

TArray<FString> FSLPlantMesh::FindProblems() const
{
	TArray<FString> Problems;
	if (Triangles.IsEmpty())
	{
		Problems.Add(TEXT("Die Pflanze hat keine Flaechen"));
	}
	for (int32 Index = 0; Index < Vertices.Num() && Problems.IsEmpty(); ++Index)
	{
		const FSLPlantVertex& Vertex = Vertices[Index];
		if (Vertex.Place.ContainsNaN() || Vertex.Uv.ContainsNaN())
		{
			Problems.Add(FString::Printf(TEXT("Ecke %d ist keine Zahl"), Index));
		}
		else if (!FMath::IsNearlyEqual(Vertex.Normal.Size(), 1.0f, 0.01f))
		{
			Problems.Add(FString::Printf(TEXT("Ecke %d hat eine Normale der Laenge %.3f"), Index, Vertex.Normal.Size()));
		}
		else if (!Limbs.IsValidIndex(Vertex.Limb))
		{
			Problems.Add(FString::Printf(TEXT("Ecke %d gehoert zu Ast %d, den es nicht gibt"), Index, Vertex.Limb));
		}
	}
	for (int32 Index = 0; Index < Triangles.Num() && Problems.IsEmpty(); ++Index)
	{
		const FTriangle& Triangle = Triangles[Index];
		const bool bCorners = Vertices.IsValidIndex(Triangle.Corners.X) && Vertices.IsValidIndex(Triangle.Corners.Y) && Vertices.IsValidIndex(Triangle.Corners.Z);
		if (!bCorners || !Slots.IsValidIndex(Triangle.Slot))
		{
			Problems.Add(FString::Printf(TEXT("Dreieck %d zeigt ins Leere"), Index));
		}
	}
	return Problems;
}

TArray<FSLTubePoint> FSLPlantTube::Refine(TConstArrayView<FSLTubePoint> Points)
{
	TArray<FSLTubePoint> Result;
	for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
	{
		const FSLTubePoint& From = Points[Index];
		const FSLTubePoint& To = Points[Index + 1];
		const FVector Before = Index > 0 ? Points[Index - 1].Place : From.Place * 2.0 - To.Place;
		const FVector After = Index + 2 < Points.Num() ? Points[Index + 2].Place : To.Place * 2.0 - From.Place;
		const double LengthCm = FVector::Dist(From.Place, To.Place);
		const double RadiusCm = FMath::Max(From.RadiusCm, To.RadiusCm);
		// Dicke Rinde braucht Ringe für ihre Form, dünne Zweige nur für den Bogen.
		const double StepCm = GetCoarseness(FMath::Min(From.Place.Z, To.Place.Z)) * (RadiusCm > ReliefRadiusCm ? BarkStepCm * 1.25 : FMath::Max(RadiusCm * 8.0, 6.0));
		const int32 StepCount = FMath::Clamp(FMath::RoundToInt32(LengthCm / StepCm), 1, 200);
		for (int32 Step = 0; Step < StepCount; ++Step)
		{
			const double T = static_cast<double>(Step) / StepCount;
			FSLTubePoint& Point = Result.AddDefaulted_GetRef();
			// Kurve von Catmull und Rom
			Point.Place = (From.Place * 2.0 + (To.Place - Before) * T + (Before * 2.0 - From.Place * 5.0 + To.Place * 4.0 - After) * T * T
				+ (From.Place * 3.0 - Before - To.Place * 3.0 + After) * T * T * T) * 0.5;
			Point.RadiusCm = FMath::Lerp(From.RadiusCm, To.RadiusCm, T);
			Point.BranchShare01 = FMath::Lerp(From.BranchShare01, To.BranchShare01, T);
		}
	}
	if (!Points.IsEmpty())
	{
		Result.Add(Points.Last());
	}
	return Result;
}

void FSLPlantTube::Add(FSLPlantMesh& Mesh, TConstArrayView<FSLTubePoint> Points, const FSLTubeLook& Look, bool bCapEnd)
{
	if (Points.Num() < 2)
	{
		return;
	}
	FVector Axis = (Points[1].Place - Points[0].Place).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	FVector Side;
	FVector Up;
	Axis.FindBestAxisVectors(Side, Up);

	// Bei dicken Stämmen läuft die Textur ganze Male herum, dann gibt es keine Naht. Dünne Äste spiegeln sie auf halbem Weg.
	const double SizeCm = Look.TextureSizeCm;
	const double GirthCm = UE_DOUBLE_TWO_PI * Points[Points.Num() / 4].RadiusCm;
	const int32 RepeatCount = FMath::Max(FMath::RoundToInt32(GirthCm / SizeCm), 1);
	// Der Wechsel kommt erst weit oben, sonst sähe man am Stamm einen Ring. Bis dahin wird die Rinde mit dem Ast feiner.
	const auto Repeats = [SizeCm, RepeatCount](double RadiusCm, bool bBefore) { return UE_DOUBLE_TWO_PI * RadiusCm > (bBefore ? 0.12 : 0.5) * RepeatCount * SizeCm; };

	double AlongCm = Look.OffsetCm;
	FRing Last;
	bool bLastRepeats = false;
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		const FSLTubePoint& Point = Points[Index];
		if (Index > 0)
		{
			AlongCm += FVector::Dist(Points[Index - 1].Place, Point.Place);
			const FVector Ahead = Index + 1 < Points.Num() ? Points[Index + 1].Place : Point.Place;
			const FVector NewAxis = (Ahead - Points[Index - 1].Place).GetSafeNormal(UE_SMALL_NUMBER, Axis);
			// Der Ring dreht sich mit der Achse mit, ohne sich um sie zu verdrehen.
			Side = FQuat::FindBetweenNormals(Axis, NewAxis).RotateVector(Side);
			Axis = NewAxis;
			Side = (Side - Axis * FVector::DotProduct(Side, Axis)).GetSafeNormal(UE_SMALL_NUMBER, Side);
		}
		Up = FVector::CrossProduct(Axis, Side);

		const int32 CornerCount = GetCornerCount(Point.RadiusCm, Point.Place.Z);
		const double Slope = Index + 1 < Points.Num() ? (Point.RadiusCm - Points[Index + 1].RadiusCm) / FMath::Max(FVector::Dist(Point.Place, Points[Index + 1].Place), 0.1) : 0.0;
		const uint8 TrunkShare = Look.TrunkShare ? ToByte(Look.TrunkShare(Point.Place)) : 0;
		const uint8 BranchShare = ToByte(Point.BranchShare01);

		const auto AddRing = [&](bool bRepeats)
		{
			const auto GetU = [&](double AngleRad)
			{
				return bRepeats ? RepeatCount * SizeCm * AngleRad / UE_DOUBLE_TWO_PI : Point.RadiusCm * (AngleRad < UE_DOUBLE_PI ? AngleRad : UE_DOUBLE_TWO_PI - AngleRad);
			};
			const auto GetRadius = [&](double AngleRad, double V)
			{
				const double ShapedCm = Look.Shape ? Look.Shape(AngleRad, Point.Place, Point.RadiusCm) : Point.RadiusCm;
				if (!Look.Relief || Point.RadiusCm < ReliefRadiusCm)
				{
					return ShapedCm;
				}
				const double Share01 = FMath::Clamp((Point.RadiusCm - ReliefRadiusCm) / 6.0, 0.0, 1.0);
				return ShapedCm + Look.Relief(FMath::Frac(GetU(AngleRad) / SizeCm), FMath::Frac(V / SizeCm)) * Share01;
			};
			FRing Ring;
			Ring.First = Mesh.Vertices.Num();
			Ring.CornerCount = CornerCount;
			for (int32 Corner = 0; Corner <= CornerCount; ++Corner)
			{
				const double AngleRad = UE_DOUBLE_TWO_PI * Corner / CornerCount;
				const double PlaceRad = Corner == CornerCount ? 0.0 : AngleRad;
				const FVector Out = Side * FMath::Cos(PlaceRad) + Up * FMath::Sin(PlaceRad);
				const FVector Around = Up * FMath::Cos(PlaceRad) - Side * FMath::Sin(PlaceRad);
				const double RadiusCm = GetRadius(PlaceRad, AlongCm);
				// Die Normale folgt der Form der Rinde, gemessen in beiden Richtungen.
				constexpr double ProbeCm = 1.5;
				const double ProbeRad = ProbeCm / FMath::Max(Point.RadiusCm, 0.1);
				const bool bRough = Look.Relief || Look.Shape;
				const double AroundSlope = bRough && Point.RadiusCm >= ReliefRadiusCm ? (GetRadius(FMath::Fmod(PlaceRad + ProbeRad, UE_DOUBLE_TWO_PI), AlongCm) - RadiusCm) / ProbeCm : 0.0;
				const double AlongSlope = bRough && Point.RadiusCm >= ReliefRadiusCm ? (GetRadius(PlaceRad, AlongCm + ProbeCm) - RadiusCm) / ProbeCm : 0.0;

				FSLPlantVertex& Vertex = Mesh.Vertices.AddDefaulted_GetRef();
				Vertex.Place = FVector3f(Point.Place + Out * RadiusCm);
				Vertex.Normal = FVector3f((Out - Around * FMath::Clamp(AroundSlope, -1.5, 1.5) + Axis * (Slope - FMath::Clamp(AlongSlope, -1.5, 1.5))).GetSafeNormal(UE_SMALL_NUMBER, Out));
				Vertex.Uv = FVector2f(static_cast<float>(GetU(AngleRad) / 100.0), static_cast<float>(AlongCm / 100.0));
				Vertex.Motion = FColor(TrunkShare, BranchShare, 0, Look.Beat);
				Vertex.Limb = Look.Limb;
			}
			return Ring;
		};

		const bool bRepeats = (Index == 0 || bLastRepeats) && Repeats(Point.RadiusCm, bLastRepeats);
		if (Index > 0)
		{
			// Wechselt die Textur ihre Art, bekommt die Stelle zwei Ringe.
			const FRing End = AddRing(bLastRepeats);
			Stitch(Mesh, Last, End, Look.Slot);
			Last = End;
		}
		if (Index == 0 || bRepeats != bLastRepeats)
		{
			Last = AddRing(bRepeats);
			bLastRepeats = bRepeats;
		}
	}

	if (bCapEnd)
	{
		FSLPlantVertex Middle = Mesh.Vertices[Last.First];
		Middle.Place = FVector3f(Points.Last().Place + Axis * Points.Last().RadiusCm * 0.3);
		Middle.Normal = FVector3f(Axis);
		const int32 Tip = Mesh.Vertices.Add(Middle);
		for (int32 Corner = 0; Corner < Last.CornerCount; ++Corner)
		{
			Mesh.AddTriangle(Last.First + Corner, Last.First + Corner + 1, Tip, FVector3f(Axis), Look.Slot);
		}
	}
}
