#include "SLRoadMeshBuilder.h"

#include "SLBuildingTypes.h"
#include "SLJunctionShape.h"
#include "SLLog.h"
#include "SLRoadSettings.h"

#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshAttributes.h"
#endif

const FName USLRoadMeshBuilder::MarkingSlot = TEXT("Marking");
const FName USLRoadMeshBuilder::CurbSlot = TEXT("Curb");
const FName USLRoadMeshBuilder::SidewalkSlot = TEXT("Sidewalk");
const FName USLRoadMeshBuilder::RailSlot = TEXT("Rail");

namespace
{
	using FStreet = FSLStreetDims;
	using FRow = FSLRoadPath::FRow;

	/** Die Fahrbahn hat keine Unterseite. Der Rand reicht so tief, damit von der Seite kein Spalt zum Gelände bleibt. */
	constexpr double SkirtCm = FSLBuildingDims::FootingCm;

	/** So viel tiefer liegt das Ende, das unter die Nachbarfahrbahn reicht. */
	constexpr double OverlapDropCm = 1.0;

	// Leitplanke
	constexpr double RailBottomCm = 45.0;
	constexpr double RailTopCm = 76.0;
	constexpr double RailDepthCm = 8.0;
	constexpr double RailPostCm = 12.0;

	/** Abstand der Leitplanke vom Rand der Fahrbahn. */
	constexpr double RailGapCm = 40.0;

	/** Ab dieser Breite steht auf dem Mittelstreifen eine Leitplanke. */
	constexpr double MinRailMedianCm = 100.0;

	/** Breite der Balken auf dem Überweg, die Lücken sind genauso breit. */
	constexpr double CrosswalkBarCm = 50.0;

	/** Schnitte, die näher beieinanderliegen, werden zu einem. */
	constexpr double SameCutCm = 0.5;

	constexpr double MinTriangleAreaCm2 = 0.1;

	/** Linie im Querschnitt von A nach B: X nach rechts, Y nach oben. Links der Laufrichtung ist außen. */
	struct FSection
	{
		FVector2D A;
		FVector2D B;
		FName Slot;
	};

	void AddTriangle(FSLRoadMesh& Mesh, int32 A, int32 B, int32 C, const FVector& Outward, FName Slot)
	{
		const FVector& Origin = Mesh.Vertices[A].Position;
		const FVector Normal = FVector::CrossProduct(Mesh.Vertices[C].Position - Origin, Mesh.Vertices[B].Position - Origin);
		if (Normal.Size() < 2.0 * MinTriangleAreaCm2)
		{
			// In engen Bögen fallen innen Punkte zusammen.
			return;
		}
		const bool bFlip = FVector::DotProduct(Normal, Outward) < 0.0;
		Mesh.Triangles.Add({ { A, bFlip ? C : B, bFlip ? B : C }, Slot });
	}

	void AddQuad(FSLRoadMesh& Mesh, const FVector (&Corners)[4], const FVector& Normal, FName Slot)
	{
		const FVector Along = (Corners[1] - Corners[0]).GetSafeNormal();
		const FVector Across = FVector::CrossProduct(Normal, Along);
		const int32 First = Mesh.Vertices.Num();
		for (const FVector& Corner : Corners)
		{
			const FVector FromStart = Corner - Corners[0];
			Mesh.Vertices.Add({ Corner, Normal, FVector2D(FVector::DotProduct(FromStart, Along), FVector::DotProduct(FromStart, Across)) / 100.0 });
		}
		AddTriangle(Mesh, First, First + 1, First + 2, Normal, Slot);
		AddTriangle(Mesh, First, First + 2, First + 3, Normal, Slot);
	}

	FVector GetUp(const FRow& Row)
	{
		return FVector::CrossProduct(Row.Direction, Row.GetRight()).GetSafeNormal();
	}

	/** Zieht eine Linie des Querschnitts an allen Reihen entlang. SlotAt wählt das Material je Abschnitt zwischen zwei Reihen. */
	void Sweep(FSLRoadMesh& Mesh, TConstArrayView<FRow> Rows, const FSection& Section, TFunctionRef<FName(int32)> SlotAt)
	{
		const FVector2D Way = (Section.B - Section.A).GetSafeNormal();
		const FVector2D Outward(-Way.Y, Way.X);
		const double WidthM = FVector2D::Distance(Section.A, Section.B) / 100.0;
		const int32 First = Mesh.Vertices.Num();
		for (const FRow& Row : Rows)
		{
			const FVector Right = Row.GetRight();
			const FVector Normal = Right * Outward.X + GetUp(Row) * Outward.Y;
			const double AlongM = Row.DistanceCm / 100.0;
			// Auf der Fahrbahn zählt die Textur von der Mittellinie aus, dann läuft sie über alle Streifen durch.
			const double StartM = FMath::IsNearlyZero(Way.Y) ? Section.A.X / 100.0 : 0.0;
			Mesh.Vertices.Add({ Row.Position + Right * Section.A.X + FVector(0.0, 0.0, Section.A.Y), Normal, FVector2D(StartM, AlongM) });
			Mesh.Vertices.Add({ Row.Position + Right * Section.B.X + FVector(0.0, 0.0, Section.B.Y), Normal, FVector2D(StartM + WidthM, AlongM) });
		}
		for (int32 Index = 0; Index < Rows.Num() - 1; ++Index)
		{
			const int32 Corner = First + 2 * Index;
			const FVector& Normal = Mesh.Vertices[Corner].Normal;
			const FName Slot = SlotAt(Index);
			AddTriangle(Mesh, Corner, Corner + 1, Corner + 3, Normal, Slot);
			AddTriangle(Mesh, Corner, Corner + 3, Corner + 2, Normal, Slot);
		}
	}

	void Sweep(FSLRoadMesh& Mesh, TConstArrayView<FRow> Rows, const FSection& Section)
	{
		Sweep(Mesh, Rows, Section, [&Section](int32) { return Section.Slot; });
	}

	/** Bordstein und Gehweg. Side ist 1 für den rechten und -1 für den linken Rand, EdgeCm der Abstand des Rands von der Linie. */
	void AddSidewalk(FSLRoadMesh& Mesh, TConstArrayView<FRow> Rows, double EdgeCm, double Side)
	{
		const FName CurbSlot = USLRoadMeshBuilder::CurbSlot;
		const FName WalkSlot = USLRoadMeshBuilder::SidewalkSlot;
		const FVector2D Foot(EdgeCm, -SkirtCm);
		const FVector2D Top(EdgeCm, FStreet::CurbHeightCm);
		const FVector2D CurbEnd(EdgeCm + Side * FStreet::CurbWidthCm, FStreet::CurbHeightCm);
		const FVector2D WalkEnd(EdgeCm + Side * FStreet::SidewalkWidthCm, FStreet::CurbHeightCm);
		const FVector2D OuterFoot(WalkEnd.X, -SkirtCm);
		const FSection Sections[] = { { Foot, Top, CurbSlot }, { Top, CurbEnd, CurbSlot }, { CurbEnd, WalkEnd, WalkSlot }, { WalkEnd, OuterFoot, WalkSlot } };
		for (const FSection& Section : Sections)
		{
			// Links läuft der Querschnitt andersherum, sonst zeigten die Flächen nach innen.
			Sweep(Mesh, Rows, Side > 0.0 ? Section : FSection{ Section.B, Section.A, Section.Slot });
		}
	}

	void AddRail(FSLRoadMesh& Mesh, const FSLRoadPath& Path, double OffsetCm)
	{
		const FName Slot = USLRoadMeshBuilder::RailSlot;
		const double LeftCm = OffsetCm - RailDepthCm / 2.0;
		const double RightCm = OffsetCm + RailDepthCm / 2.0;
		const FVector2D Loop[] = { FVector2D(LeftCm, RailBottomCm), FVector2D(LeftCm, RailTopCm), FVector2D(RightCm, RailTopCm), FVector2D(RightCm, RailBottomCm) };
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Sweep(Mesh, Path.Rows, { Loop[Index], Loop[(Index + 1) % 4], Slot });
		}
		for (int32 Index = 0; Index < Path.Rows.Num(); Index += Path.RowsPerUnit)
		{
			const FRow& Row = Path.Rows[Index];
			const FVector Forward = FVector(Row.Direction.X, Row.Direction.Y, 0.0).GetSafeNormal() * (RailPostCm / 2.0);
			const FVector Right = Row.GetRight() * (RailPostCm / 2.0 - RailDepthCm / 4.0);
			const FVector Foot = Row.Position + Row.GetRight() * OffsetCm - FVector(0.0, 0.0, SkirtCm);
			const FVector Rise(0.0, 0.0, SkirtCm + RailTopCm - 1.0);
			const FVector Around[] = { Forward + Right, Forward - Right, -Forward - Right, -Forward + Right };
			for (int32 Side = 0; Side < 4; ++Side)
			{
				const FVector A = Foot + Around[Side];
				const FVector B = Foot + Around[(Side + 1) % 4];
				AddQuad(Mesh, { A, B, B + Rise, A + Rise }, (Around[Side] + Around[(Side + 1) % 4]).GetSafeNormal(), Slot);
			}
			AddQuad(Mesh, { Foot + Around[0] + Rise, Foot + Around[1] + Rise, Foot + Around[2] + Rise, Foot + Around[3] + Rise }, FVector::UpVector, Slot);
		}
	}

	/** Reihen entlang einer waagerechten Linie, an jedem Knick in der mittleren Richtung. */
	TArray<FRow> MakeRows(const TArray<FVector>& Points)
	{
		TArray<FRow> Rows;
		double DistanceCm = 0.0;
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			const FVector In = Index > 0 ? (Points[Index] - Points[Index - 1]).GetSafeNormal() : FVector::ZeroVector;
			const FVector Out = Index < Points.Num() - 1 ? (Points[Index + 1] - Points[Index]).GetSafeNormal() : FVector::ZeroVector;
			DistanceCm += Index > 0 ? FVector::Dist(Points[Index], Points[Index - 1]) : 0.0;
			FRow& Row = Rows.AddDefaulted_GetRef();
			Row.Position = Points[Index];
			Row.Direction = (In + Out).GetSafeNormal();
			Row.DistanceCm = DistanceCm;
		}
		return Rows;
	}

	/** Rand der Kreuzung vom Anschluss eines Arms bis zum Anschluss des nächsten. */
	TArray<FRow> MakeCornerRows(const FSLJunctionShape& Shape, int32 Arm)
	{
		const int32 Next = (Arm + 1) % Shape.Arms.Num();
		TArray<FVector> Points = Shape.GetCorner(Arm);
		const FVector Start = Points[0] + Shape.Arms[Arm].Direction * FVector::DotProduct(Shape.GetSocket(Arm) - Points[0], Shape.Arms[Arm].Direction);
		const FVector End = Points.Last() + Shape.Arms[Next].Direction * FVector::DotProduct(Shape.GetSocket(Next) - Points.Last(), Shape.Arms[Next].Direction);
		Points.Insert(Start, 0);
		Points.Add(End);
		return MakeRows(Points);
	}

	void SortCuts(TArray<double>& Cuts)
	{
		Cuts.Sort();
		for (int32 Index = Cuts.Num() - 1; Index > 0; --Index)
		{
			if (Cuts[Index] - Cuts[Index - 1] < SameCutCm)
			{
				Cuts.RemoveAt(Index);
			}
		}
	}

	/** Zebrastreifen gibt es an Ampeln in der Stadt. */
	bool HasCrosswalk(const FSLJunctionRecord& Record, const FSLRoadProfile& Profile)
	{
		return Record.bHasLights && Profile.bHasMarkings && Profile.Kind != ESLRoadKind::Highway;
	}

	/** Haltelinie an Ampeln und dort, wo eine Straße mit höherem Rang kreuzt. */
	bool HasStopLine(const FSLJunctionRecord& Record, const FSLJunctionArm& Arm)
	{
		const bool bYields = Record.Arms.ContainsByPredicate([&Arm](const FSLJunctionArm& Other) { return Other.Profile.Kind < Arm.Profile.Kind; });
		return Arm.GetInLaneCount() > 0 && Arm.Profile.bHasMarkings && (Record.bHasLights || bYields);
	}

	/** Gerades Stück eines Arms. Liefert die Schnitte quer dazu, damit die Fläche in der Mitte dieselben Ecken benutzt. */
	TArray<double> AddThroat(FSLRoadMesh& Mesh, const FSLJunctionShape& Shape, const FSLJunctionRecord& Record, int32 ArmIndex)
	{
		const FSLJunctionArm& Arm = Record.Arms[ArmIndex];
		const FSLJunctionShape::FArm& Place = Shape.Arms[ArmIndex];
		const FSLRoadProfile& Profile = Arm.Profile;
		const double HalfCm = Profile.GetHalfWidthCm();
		const double LanesCm = Profile.LaneCount * Profile.LaneWidthCm;
		const double StopRightCm = Profile.bOneWay ? LanesCm / 2.0 : -Profile.MedianWidthCm / 2.0;
		const double StopLeftCm = StopRightCm - LanesCm;
		const TArray<FSLRoadBand> Bands = USLRoadMeshBuilder::MakeBands(Profile);

		// Von innen nach außen: Lücke, Überweg, Lücke, Haltelinie, Fahrbahn mit Linien
		const double WalkStart = Place.CornerCm + FSLJunctionShape::CrosswalkStartCm;
		const double WalkEnd = Place.CornerCm + FSLJunctionShape::CrosswalkEndCm;
		const double StopStart = Place.CornerCm + FSLJunctionShape::StopStartCm;
		const double StopEnd = Place.CornerCm + FSLJunctionShape::StopEndCm;
		const bool bCrosswalk = HasCrosswalk(Record, Profile);
		const bool bStopLine = HasStopLine(Record, Arm);

		TArray<double> Across = { -HalfCm, HalfCm };
		for (const FSLRoadBand& Band : Bands)
		{
			Across.Add(Band.RightCm);
		}
		if (bStopLine)
		{
			Across.Append({ StopLeftCm, StopRightCm });
		}
		for (double Cut = -HalfCm + CrosswalkBarCm; bCrosswalk && Cut < HalfCm; Cut += CrosswalkBarCm)
		{
			Across.Add(Cut);
		}
		SortCuts(Across);
		TArray<double> Along = { Place.CornerCm, WalkStart, WalkEnd, StopStart, StopEnd, Place.SocketCm };
		SortCuts(Along);

		const auto GetSlot = [&](double AlongCm, double AcrossCm)
		{
			const bool bOnWalk = bCrosswalk && AlongCm > WalkStart && AlongCm < WalkEnd;
			const bool bOnStop = bStopLine && AlongCm > StopStart && AlongCm < StopEnd;
			if (bOnWalk)
			{
				return FMath::FloorToInt32((AcrossCm + HalfCm) / CrosswalkBarCm) % 2 == 0 ? USLRoadMeshBuilder::MarkingSlot : Profile.Surface;
			}
			if (bOnStop)
			{
				return AcrossCm > StopLeftCm && AcrossCm < StopRightCm ? USLRoadMeshBuilder::MarkingSlot : Profile.Surface;
			}
			const FSLRoadBand* const Band = Bands.FindByPredicate([AcrossCm](const FSLRoadBand& Item) { return AcrossCm > Item.LeftCm && AcrossCm < Item.RightCm; });
			return AlongCm > StopEnd && Band != nullptr && Band->bIsLine ? USLRoadMeshBuilder::MarkingSlot : Profile.Surface;
		};
		for (int32 Row = 0; Row < Along.Num() - 1; ++Row)
		{
			for (int32 Column = 0; Column < Across.Num() - 1; ++Column)
			{
				const auto GetPoint = [&](int32 InRow, int32 InColumn) { return Shape.Center + Place.Direction * Along[InRow] + Place.Right * Across[InColumn]; };
				AddQuad(Mesh, { GetPoint(Row, Column), GetPoint(Row, Column + 1), GetPoint(Row + 1, Column + 1), GetPoint(Row + 1, Column) }, FVector::UpVector,
					GetSlot((Along[Row] + Along[Row + 1]) / 2.0, (Across[Column] + Across[Column + 1]) / 2.0));
			}
		}
		return Across;
	}
}

double USLRoadMeshBuilder::GetEdgeWidthCm(ESLRoadEdge Edge)
{
	switch (Edge)
	{
	case ESLRoadEdge::Sidewalk:
		return FStreet::SidewalkWidthCm;
	case ESLRoadEdge::Rail:
		return RailGapCm + RailPostCm;
	default:
		return 0.0;
	}
}

TArray<FSLRoadBand> USLRoadMeshBuilder::MakeBands(const FSLRoadProfile& Profile)
{
	struct FLine
	{
		double MiddleCm = 0.0;
		bool bIsDashed = false;
	};
	const double HalfCm = Profile.GetHalfWidthCm();
	TArray<FLine> Lines;
	if (Profile.bHasMarkings)
	{
		const double LanesEndCm = HalfCm - Profile.ParkingWidthCm - Profile.ShoulderWidthCm;
		const double FirstCm = Profile.bOneWay ? -LanesEndCm : Profile.MedianWidthCm / 2.0;
		if (HalfCm - LanesEndCm > LineCm)
		{
			Lines.Append({ { -LanesEndCm }, { LanesEndCm } });
		}
		for (int32 Lane = 1; Lane < Profile.LaneCount; ++Lane)
		{
			Lines.Add({ FirstCm + Lane * Profile.LaneWidthCm, /*bIsDashed*/ true });
			if (!Profile.bOneWay)
			{
				Lines.Add({ -FirstCm - Lane * Profile.LaneWidthCm, /*bIsDashed*/ true });
			}
		}
		if (!Profile.bOneWay && Profile.MedianWidthCm > LineCm)
		{
			Lines.Append({ { -FirstCm }, { FirstCm } });
		}
		else if (!Profile.bOneWay)
		{
			// Mit einer Spur je Richtung darf man überholen.
			Lines.Add({ 0.0, Profile.LaneCount == 1 });
		}
	}
	Lines.Sort([](const FLine& A, const FLine& B) { return A.MiddleCm < B.MiddleCm; });

	TArray<FSLRoadBand> Bands;
	double LastCm = -HalfCm;
	for (const FLine& Line : Lines)
	{
		Bands.Add({ LastCm, Line.MiddleCm - LineCm / 2.0 });
		LastCm = Line.MiddleCm + LineCm / 2.0;
		Bands.Add({ Line.MiddleCm - LineCm / 2.0, LastCm, /*bIsLine*/ true, Line.bIsDashed });
	}
	Bands.Add({ LastCm, HalfCm });
	return Bands;
}

FSLRoadMesh USLRoadMeshBuilder::BuildRoadway(const FSLRoadPath& Path, const FSLRoadProfile& Profile)
{
	FSLRoadMesh Mesh;
	if (Path.Rows.Num() < 2)
	{
		return Mesh;
	}
	// Beide Enden reichen etwas tiefer unter die Nachbarn.
	TArray<FRow> Rows = Path.Rows;
	const FVector Drop(0.0, 0.0, OverlapDropCm);
	FRow Start = Rows[0];
	Start.Position -= Start.Direction * OverlapCm + Drop;
	Start.DistanceCm -= OverlapCm;
	FRow End = Rows.Last();
	End.Position += End.Direction * OverlapCm - Drop;
	End.DistanceCm += OverlapCm;
	Rows.Insert(Start, 0);
	Rows.Add(End);

	const double RowsPerCm = Path.RowsPerUnit / Path.UnitCm;
	const int32 DashRows = FMath::Max(1, FMath::RoundToInt32(Profile.DashCm * RowsPerCm));
	const int32 PeriodRows = DashRows + FMath::RoundToInt32(Profile.DashGapCm * RowsPerCm);
	for (const FSLRoadBand& Band : MakeBands(Profile))
	{
		Sweep(Mesh, Rows, { FVector2D(Band.LeftCm, 0.0), FVector2D(Band.RightCm, 0.0), Profile.Surface }, [&](int32 Index)
		{
			const bool bPainted = Band.bIsLine && (!Band.bIsDashed || FMath::Max(Index - 1, 0) % PeriodRows < DashRows);
			return bPainted ? MarkingSlot : Profile.Surface;
		});
	}
	const double HalfCm = Profile.GetHalfWidthCm();
	Sweep(Mesh, Rows, { FVector2D(-HalfCm, -SkirtCm), FVector2D(-HalfCm, 0.0), Profile.Surface });
	Sweep(Mesh, Rows, { FVector2D(HalfCm, 0.0), FVector2D(HalfCm, -SkirtCm), Profile.Surface });
	return Mesh;
}

FSLRoadMesh USLRoadMeshBuilder::BuildEdges(const FSLRoadPath& Path, const FSLRoadProfile& Profile, ESLRoadEdge Left, ESLRoadEdge Right)
{
	FSLRoadMesh Mesh;
	if (Path.Rows.Num() < 2)
	{
		return Mesh;
	}
	const double HalfCm = Profile.GetHalfWidthCm();
	for (const TPair<ESLRoadEdge, double>& Edge : { TPair<ESLRoadEdge, double>(Left, -1.0), TPair<ESLRoadEdge, double>(Right, 1.0) })
	{
		if (Edge.Key == ESLRoadEdge::Sidewalk)
		{
			AddSidewalk(Mesh, Path.Rows, Edge.Value * HalfCm, Edge.Value);
		}
		else if (Edge.Key == ESLRoadEdge::Rail)
		{
			AddRail(Mesh, Path, Edge.Value * (HalfCm + RailGapCm));
		}
	}
	if (!Profile.bOneWay && Profile.MedianWidthCm >= MinRailMedianCm)
	{
		AddRail(Mesh, Path, 0.0);
	}
	return Mesh;
}

FSLRoadMesh USLRoadMeshBuilder::BuildJunction(const FSLJunctionShape& Shape, const FSLJunctionRecord& Record)
{
	FSLRoadMesh Mesh;
	const int32 Count = Shape.Arms.Num();

	// Umriss der Mitte, im Uhrzeigersinn
	TArray<FVector> Outline;
	const auto AddPoint = [&Outline](const FVector& Point)
	{
		if (Outline.IsEmpty() || !Outline.Last().Equals(Point, SameCutCm))
		{
			Outline.Add(Point);
		}
	};
	FName Surface = Record.Arms[0].Profile.Surface;
	ESLRoadKind BestKind = Record.Arms[0].Profile.Kind;
	for (int32 Arm = 0; Arm < Count; ++Arm)
	{
		const FSLRoadProfile& Profile = Record.Arms[Arm].Profile;
		if (Profile.Kind < BestKind)
		{
			BestKind = Profile.Kind;
			Surface = Profile.Surface;
		}
		for (const double AcrossCm : AddThroat(Mesh, Shape, Record, Arm))
		{
			AddPoint(Shape.Center + Shape.Arms[Arm].Direction * Shape.Arms[Arm].CornerCm + Shape.Arms[Arm].Right * AcrossCm);
		}
		for (const FVector& Point : Shape.GetCorner(Arm))
		{
			AddPoint(Point);
		}
		Sweep(Mesh, MakeCornerRows(Shape, Arm), { FVector2D(0.0, -SkirtCm), FVector2D(0.0, 0.0), Profile.Surface });
	}

	const int32 First = Mesh.Vertices.Num();
	Mesh.Vertices.Add({ Shape.Center, FVector::UpVector, FVector2D::ZeroVector });
	for (const FVector& Point : Outline)
	{
		Mesh.Vertices.Add({ Point, FVector::UpVector, FVector2D(Point - Shape.Center) / 100.0 });
	}
	for (int32 Index = 0; Index < Outline.Num(); ++Index)
	{
		AddTriangle(Mesh, First, First + 1 + Index, First + 1 + (Index + 1) % Outline.Num(), FVector::UpVector, Surface);
	}
	return Mesh;
}

FSLRoadMesh USLRoadMeshBuilder::BuildCorners(const FSLJunctionShape& Shape, const FSLJunctionRecord& Record)
{
	FSLRoadMesh Mesh;
	for (int32 Arm = 0; Arm < Shape.Arms.Num(); ++Arm)
	{
		if (Record.Arms[Arm].bSidewalk)
		{
			AddSidewalk(Mesh, MakeCornerRows(Shape, Arm), 0.0, -1.0);
		}
	}
	return Mesh;
}

#if WITH_EDITOR
void USLRoadMeshBuilder::Write(UStaticMesh& Target, const FSLRoadMesh& Mesh, const FTransform& Origin, const USLRoadSettings& Settings)
{
	TArray<FStaticMaterial> Materials;
	TMap<FName, FPolygonGroupID> Groups;
	FMeshDescription Description;
	FStaticMeshAttributes Attributes(Description);
	Attributes.Register();
	TPolygonGroupAttributesRef<FName> SlotNames = Attributes.GetPolygonGroupMaterialSlotNames();
	for (const FSLRoadMesh::FTriangle& Triangle : Mesh.Triangles)
	{
		if (!Groups.Contains(Triangle.Slot))
		{
			const FPolygonGroupID Group = Description.CreatePolygonGroup();
			SlotNames[Group] = Triangle.Slot;
			Groups.Add(Triangle.Slot, Group);
			Materials.Add(FStaticMaterial(Settings.FindMaterial(Triangle.Slot), Triangle.Slot, Triangle.Slot));
		}
	}

	TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector2f> Uvs = Attributes.GetVertexInstanceUVs();
	// Nur benutzte Ecken, in engen Bögen bleiben welche übrig.
	TMap<int32, FVertexInstanceID> Corners;
	const auto FindCorner = [&](int32 Index)
	{
		if (const FVertexInstanceID* const Known = Corners.Find(Index))
		{
			return *Known;
		}
		const FSLRoadMesh::FVertex& Vertex = Mesh.Vertices[Index];
		const FVertexID Point = Description.CreateVertex();
		Positions[Point] = FVector3f(Origin.InverseTransformPosition(Vertex.Position));
		const FVertexInstanceID Corner = Description.CreateVertexInstance(Point);
		Normals[Corner] = FVector3f(Origin.InverseTransformVectorNoScale(Vertex.Normal));
		Uvs.Set(Corner, 0, FVector2f(Vertex.Uv));
		return Corners.Add(Index, Corner);
	};
	for (const FSLRoadMesh::FTriangle& Triangle : Mesh.Triangles)
	{
		const FVertexInstanceID TriangleCorners[] = { FindCorner(Triangle.Corners[0]), FindCorner(Triangle.Corners[1]), FindCorner(Triangle.Corners[2]) };
		Description.CreateTriangle(Groups[Triangle.Slot], TriangleCorners);
	}

	Target.SetStaticMaterials(Materials);
	Target.SetNumSourceModels(1);
	FMeshBuildSettings& Build = Target.GetSourceModel(0).BuildSettings;
	Build.bRecomputeNormals = false;
	Build.bRecomputeTangents = true;
	Build.bUseMikkTSpace = true;
	Build.bRemoveDegenerates = false;
	Build.bGenerateLightmapUVs = false;
	// Texturkoordinaten sind Meter, halbe Genauigkeit wäre auf langen Straßen sichtbar.
	Build.bUseFullPrecisionUVs = true;
	FMeshDescription* const Stored = Target.CreateMeshDescription(0);
	if (!ensureMsgf(Stored != nullptr, TEXT("%s: Der Editor legt keine Mesh-Beschreibung an"), *Target.GetName()))
	{
		return;
	}
	*Stored = MoveTemp(Description);
	Target.CommitMeshDescription(0);

	// [PRÜFEN] Get/SetNaniteSettings gibt es seit 5.7. Die Kollision entsteht aus dem Ersatz-Mesh, deshalb darf es kein Dreieck verlieren.
	FMeshNaniteSettings Nanite = Target.GetNaniteSettings();
	Nanite.bEnabled = true;
	Nanite.FallbackTarget = ENaniteFallbackTarget::PercentTriangles;
	Nanite.FallbackPercentTriangles = 1.0f;
	Target.SetNaniteSettings(Nanite);

	Target.CreateBodySetup();
	UBodySetup& Body = *Target.GetBodySetup();
	Body.AggGeom.EmptyElements();
	Body.CollisionTraceFlag = CTF_UseComplexAsSimple;
	Body.InvalidatePhysicsData();
	Target.Build(/*bInSilent*/ true);
	Body.CreatePhysicsMeshes();
}
#endif
