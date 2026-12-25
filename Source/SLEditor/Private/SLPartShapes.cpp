#include "SLPartShapes.h"

#include "SLBuildingTypes.h"
#include "SLLog.h"
#include "SLPartCatalog.h"
#include "SLPartShapeTable.h"

namespace
{
	using FDims = FSLBuildingDims;
	using FStreet = FSLStreetDims;

	const FName WallSlot = TEXT("Wall");
	const FName GroundSlot = TEXT("Ground");
	const FName TrimSlot = TEXT("Trim");
	const FName FrameSlot = TEXT("Frame");
	const FName DoorSlot = TEXT("Door");
	const FName MetalSlot = TEXT("Metal");
	const FName RoofSlot = TEXT("Roof");
	const FName FlatRoofSlot = TEXT("FlatRoof");
	const FName FabricSlot = TEXT("Fabric");
	const FName SignSlot = TEXT("Sign");
	const FName CurbSlot = TEXT("Curb");
	const FName SidewalkSlot = TEXT("Sidewalk");
	const FName AsphaltSlot = TEXT("Asphalt");
	const FName MarkingSlot = TEXT("Marking");
	const FName YardSlot = TEXT("Yard");

	/** So tief liegt das Glas hinter der Wand. */
	constexpr double NicheCm = 15.0;

	/** Anbauten stecken so weit in ihrem Untergrund, damit keine Flächen aufeinanderliegen. */
	constexpr double SinkCm = 1.0;

	/** Einfassungen und Platten ragen so weit in die Öffnung, damit sie nicht mit der Laibung flimmern. */
	constexpr double LipCm = 0.5;

	/** Breite und Tiefe der Fensterrahmen. */
	constexpr double FrameCm = 6.0;

	constexpr double RailingHeightCm = 100.0;
	constexpr double RailingStepCm = 12.0;
	constexpr double RailingBarCm = 2.0;

	/** Segmente eines Viertelkreises. Bordstein, Gehweg und Fahrbahn müssen gleich viele haben. */
	constexpr int32 ArcSegments = 12;

	/** Breite der Fahrbahnmarkierung. */
	constexpr double MarkingCm = 12.0;

	/** Rechteck in der Wandebene. */
	struct FRect
	{
		double Left;
		double Right;
		double Bottom;
		double Top;

		TArray<FVector> AtDepth(double Y) const
		{
			return { FVector(Left, Y, Bottom), FVector(Right, Y, Bottom), FVector(Right, Y, Top), FVector(Left, Y, Top) };
		}
	};

	TArray<FVector> Shift(const TArray<FVector>& Polygon, const FVector& Offset)
	{
		TArray<FVector> Result = Polygon;
		for (FVector& Point : Result)
		{
			Point += Offset;
		}
		return Result;
	}

	/** Quader, angegeben über Rechteck und Tiefe von hinten nach vorn. */
	void AddBlock(FSLMeshShape& Shape, const FRect& Rect, double BackY, double FrontY, FName Slot)
	{
		Shape.AddLoft(Rect.AtDepth(BackY), Rect.AtDepth(FrontY), Slot);
	}

	/**
	 * Platte hinter einer sichtbaren Fläche. Nach hinten läuft sie rundum schräg zu.
	 * So stoßen Nachbarn und Hausecken nur an der Vorderkante aneinander, und nichts flimmert.
	 */
	void AddSlab(FSLMeshShape& Shape, const TArray<FVector>& Front, const FVector& Outward, double ThicknessCm, FName Slot, bool bWithFront = true)
	{
		const TArray<FVector> Back = Shift(FSLMeshShape::Inset(Front, ThicknessCm), -Outward * ThicknessCm);
		Shape.AddLoft(Front, Back, Slot, bWithFront ? Slot : FName(), Slot);
	}

	FRect GetPanel(bool bGround)
	{
		return FRect{ 0.0, FDims::BayWidthCm, bGround ? -FDims::FootingCm : 0.0, FDims::FloorHeightCm };
	}

	/** Fassadenteil mit einer Nische, deren Rückseite BackSlot trägt. */
	void AddPanelWithNiche(FSLMeshShape& Shape, const FRect& Panel, const FRect& Opening, FName Slot, FName BackSlot)
	{
		const TArray<FVector> Outer = Panel.AtDepth(0.0);
		const TArray<FVector> Inner = Opening.AtDepth(0.0);
		const TArray<FVector> Back = Opening.AtDepth(-NicheCm);
		AddSlab(Shape, Outer, FVector::RightVector, FDims::WallThicknessCm, Slot, /*bWithFront*/ false);
		const FVector Center = (Inner[0] + Inner[2]) / 2.0;
		for (int32 Index = 0; Index < Outer.Num(); ++Index)
		{
			// Vier Trapeze ohne zusätzliche Punkte am Rand, sonst entstünden Haarrisse zum Nachbarn.
			const int32 Next = (Index + 1) % Outer.Num();
			Shape.AddFace({ Outer[Index], Outer[Next], Inner[Next], Inner[Index] }, FVector::RightVector, Slot);
			Shape.AddFace({ Inner[Index], Inner[Next], Back[Next], Back[Index] }, Center - (Inner[Index] + Inner[Next]) / 2.0, Slot);
		}
		Shape.AddFace(Back, FVector::RightVector, BackSlot);
	}

	/** Rahmen, Sprossen und Querholm vor dem Glas. */
	void AddFrame(FSLMeshShape& Shape, const FRect& Glass, int32 PaneCount, double TransomCm)
	{
		const double BackY = -NicheCm - SinkCm;
		const double FrontY = -NicheCm + FrameCm;
		AddBlock(Shape, { Glass.Left, Glass.Left + FrameCm, Glass.Bottom, Glass.Top }, BackY, FrontY, FrameSlot);
		AddBlock(Shape, { Glass.Right - FrameCm, Glass.Right, Glass.Bottom, Glass.Top }, BackY, FrontY, FrameSlot);
		AddBlock(Shape, { Glass.Left + FrameCm, Glass.Right - FrameCm, Glass.Bottom, Glass.Bottom + FrameCm }, BackY, FrontY, FrameSlot);
		AddBlock(Shape, { Glass.Left + FrameCm, Glass.Right - FrameCm, Glass.Top - FrameCm, Glass.Top }, BackY, FrontY, FrameSlot);

		const FRect Inside{ Glass.Left + FrameCm, Glass.Right - FrameCm, Glass.Bottom + FrameCm, Glass.Top - FrameCm };
		for (int32 Pane = 1; Pane < PaneCount; ++Pane)
		{
			const double X = FMath::Lerp(Glass.Left, Glass.Right, static_cast<double>(Pane) / PaneCount);
			AddBlock(Shape, { X - FrameCm / 2.0, X + FrameCm / 2.0, Inside.Bottom, Inside.Top }, BackY, FrontY - SinkCm, FrameSlot);
		}
		if (TransomCm > 0.0)
		{
			// Etwas weiter hinten als die Sprossen, weil sich beide kreuzen.
			const double Z = Glass.Bottom + TransomCm;
			AddBlock(Shape, { Inside.Left, Inside.Right, Z - FrameCm / 2.0, Z + FrameCm / 2.0 }, BackY, FrontY - 2.0 * SinkCm, FrameSlot);
		}
	}

	/** Senkrechte Stäbe in gleichen Abständen. From und To sind Fußpunkte auf einer gemeinsamen Achse. */
	void AddRailingBars(FSLMeshShape& Shape, const FVector& From, const FVector& To)
	{
		const FVector Half(RailingBarCm / 2.0, RailingBarCm / 2.0, 0.0);
		// Die Stäbe enden im Handlauf.
		const FVector Up(0.0, 0.0, RailingHeightCm - RailingBarCm);
		const int32 GapCount = FMath::Max(1, FMath::CeilToInt32(FVector::Dist(From, To) / RailingStepCm));
		for (int32 Index = 0; Index <= GapCount; ++Index)
		{
			const FVector Foot = FMath::Lerp(From, To, static_cast<double>(Index) / GapCount);
			Shape.AddBox(FBox(Foot - Half, Foot + Half + Up), MetalSlot);
		}
	}

	void AddHandrail(FSLMeshShape& Shape, const FVector& Min, const FVector& Max)
	{
		const FVector Side(RailingBarCm, RailingBarCm, 0.0);
		const FVector Bottom(0.0, 0.0, RailingHeightCm - 2.0 * RailingBarCm);
		const FVector Top(0.0, 0.0, RailingHeightCm);
		Shape.AddBox(FBox(Min - Side + Bottom, Max + Side + Top), MetalSlot);
	}

	void AddBalcony(FSLMeshShape& Shape, const FRect& Opening, double DepthCm)
	{
		constexpr double SideCm = 20.0;
		constexpr double ThicknessCm = 16.0;
		constexpr double RailInsetCm = 5.0;
		const FRect Plate{ Opening.Left - SideCm, Opening.Right + SideCm, Opening.Bottom - ThicknessCm, Opening.Bottom + LipCm };
		AddBlock(Shape, Plate, -SinkCm, DepthCm, TrimSlot);

		// Die Stäbe stecken in der Platte.
		const double FootZ = Opening.Bottom - SinkCm;
		const FVector FrontLeft(Plate.Left + RailInsetCm, DepthCm - RailInsetCm, FootZ);
		const FVector FrontRight(Plate.Right - RailInsetCm, DepthCm - RailInsetCm, FootZ);
		AddRailingBars(Shape, FrontLeft, FrontRight);
		AddHandrail(Shape, FrontLeft, FrontRight);
		for (const FVector& Front : { FrontLeft, FrontRight })
		{
			// An der Ecke steht schon ein Stab, und der seitliche Handlauf stößt stumpf an den vorderen.
			const FVector Wall(Front.X, RailInsetCm, FootZ);
			AddRailingBars(Shape, Wall, Front - FVector(0.0, RailingStepCm, 0.0));
			AddHandrail(Shape, Wall, Front - FVector(0.0, 2.0 * RailingBarCm, 0.0));
		}
	}

	/** Einfassung, Fensterbank und Verdachung. */
	void AddOrnaments(FSLMeshShape& Shape, const FRect& Opening, const FSLOpeningRow& Row)
	{
		constexpr double SurroundOutCm = 4.0;
		constexpr double LedgeHeightCm = 6.0;
		constexpr double HoodHeightCm = 10.0;
		constexpr double OverlapCm = 5.0;
		if (Row.SurroundCm > 0.0)
		{
			AddBlock(Shape, { Opening.Left - Row.SurroundCm, Opening.Left + LipCm, Opening.Bottom, Opening.Top - LipCm }, -SinkCm, SurroundOutCm, TrimSlot);
			AddBlock(Shape, { Opening.Right - LipCm, Opening.Right + Row.SurroundCm, Opening.Bottom, Opening.Top - LipCm }, -SinkCm, SurroundOutCm, TrimSlot);
			AddBlock(Shape, { Opening.Left - Row.SurroundCm, Opening.Right + Row.SurroundCm, Opening.Top - LipCm, Opening.Top + Row.SurroundCm }, -SinkCm, SurroundOutCm, TrimSlot);
		}
		const double SideCm = Row.SurroundCm + OverlapCm;
		if (Row.LedgeCm > 0.0)
		{
			AddBlock(Shape, { Opening.Left - SideCm, Opening.Right + SideCm, Opening.Bottom - LedgeHeightCm, Opening.Bottom + LipCm }, -SinkCm, Row.LedgeCm, TrimSlot);
		}
		if (Row.HoodCm > 0.0)
		{
			const double HoodZ = Opening.Top + Row.SurroundCm - LipCm;
			AddBlock(Shape, { Opening.Left - SideCm, Opening.Right + SideCm, HoodZ, HoodZ + HoodHeightCm }, -SinkCm, Row.HoodCm, TrimSlot);
		}
	}

	FRect GetOpening(const FSLOpeningRow& Row)
	{
		const double Middle = FDims::BayWidthCm / 2.0;
		return FRect{ Middle - Row.WidthCm / 2.0, Middle + Row.WidthCm / 2.0, Row.SillCm, Row.SillCm + Row.HeightCm };
	}

	void AddWindow(FSLMeshShape& Shape, const FSLOpeningRow& Row, bool bGround)
	{
		const FName Slot = bGround ? GroundSlot : WallSlot;
		const FRect Opening = GetOpening(Row);
		AddPanelWithNiche(Shape, GetPanel(bGround), Opening, Slot, FSLMeshShape::GlassSlot);
		if (Row.PillarCm > 0.0)
		{
			constexpr double PillarBehindCm = 3.0;
			const double Middle = FDims::BayWidthCm / 2.0;
			const FRect Pillar{ Middle - Row.PillarCm / 2.0, Middle + Row.PillarCm / 2.0, Opening.Bottom, Opening.Top };
			AddBlock(Shape, Pillar, -NicheCm - SinkCm, -PillarBehindCm, Slot);
			AddFrame(Shape, { Opening.Left, Pillar.Left, Opening.Bottom, Opening.Top }, Row.PaneCount, Row.TransomCm);
			AddFrame(Shape, { Pillar.Right, Opening.Right, Opening.Bottom, Opening.Top }, Row.PaneCount, Row.TransomCm);
		}
		else
		{
			AddFrame(Shape, Opening, Row.PaneCount, Row.TransomCm);
		}
		AddOrnaments(Shape, Opening, Row);
		if (Row.BalconyCm > 0.0)
		{
			AddBalcony(Shape, Opening, Row.BalconyCm);
		}
		else if (Row.bRailing)
		{
			// Vor der Wand und beiderseits etwas breiter als die Öffnung.
			constexpr double OutCm = 5.0;
			constexpr double SideCm = 3.0;
			const FVector Left(Opening.Left - SideCm, OutCm, Opening.Bottom);
			const FVector Right(Opening.Right + SideCm, OutCm, Opening.Bottom);
			AddRailingBars(Shape, Left, Right);
			AddHandrail(Shape, Left, Right);
		}
	}

	/** Türblatt mit Griff. Lichte Maße 95 x 210 cm. */
	void AddDoorLeaf(FSLMeshShape& Shape, double Left, bool bGlazed)
	{
		constexpr double LeafCm = 4.0;
		constexpr double StileCm = 10.0;
		constexpr double KickCm = 25.0;
		const double BackY = -NicheCm - SinkCm;
		const double FrontY = -NicheCm + LeafCm;
		const FRect Leaf{ Left, Left + FDims::DoorWidthCm, 0.0, FDims::DoorHeightCm };
		if (bGlazed)
		{
			AddBlock(Shape, { Leaf.Left, Leaf.Left + StileCm, Leaf.Bottom, Leaf.Top }, BackY, FrontY, DoorSlot);
			AddBlock(Shape, { Leaf.Right - StileCm, Leaf.Right, Leaf.Bottom, Leaf.Top }, BackY, FrontY, DoorSlot);
			AddBlock(Shape, { Leaf.Left + StileCm, Leaf.Right - StileCm, Leaf.Bottom, KickCm }, BackY, FrontY, DoorSlot);
			AddBlock(Shape, { Leaf.Left + StileCm, Leaf.Right - StileCm, Leaf.Top - StileCm, Leaf.Top }, BackY, FrontY, DoorSlot);
		}
		else
		{
			constexpr double PanelOutCm = 1.5;
			const double MiddleZ = FDims::DoorHeightCm / 2.0;
			AddBlock(Shape, Leaf, BackY, FrontY, DoorSlot);
			AddBlock(Shape, { Leaf.Left + StileCm, Leaf.Right - StileCm, KickCm, MiddleZ - StileCm }, FrontY - SinkCm, FrontY + PanelOutCm, DoorSlot);
			AddBlock(Shape, { Leaf.Left + StileCm, Leaf.Right - StileCm, MiddleZ + StileCm, Leaf.Top - StileCm }, FrontY - SinkCm, FrontY + PanelOutCm, DoorSlot);
		}
		constexpr double HandleOutCm = 5.0;
		AddBlock(Shape, { Leaf.Right - 7.0, Leaf.Right - 3.0, 95.0, 125.0 }, FrontY - SinkCm, FrontY + HandleOutCm, MetalSlot);
	}

	/** Pfosten beiderseits des Türblatts und Riegel darüber. */
	void AddDoorCase(FSLMeshShape& Shape, double Left, double TopCm)
	{
		const double BackY = -NicheCm - SinkCm;
		const double FrontY = -NicheCm + FrameCm;
		const double Right = Left + 2.0 * FrameCm + FDims::DoorWidthCm;
		AddBlock(Shape, { Left, Left + FrameCm, 0.0, TopCm }, BackY, FrontY, FrameSlot);
		AddBlock(Shape, { Right - FrameCm, Right, 0.0, TopCm }, BackY, FrontY, FrameSlot);
		AddBlock(Shape, { Left + FrameCm, Right - FrameCm, FDims::DoorHeightCm, FDims::DoorHeightCm + FrameCm }, BackY, FrontY, FrameSlot);
	}

	void AddDoor(FSLMeshShape& Shape, const FSLOpeningRow& Row, bool bShop, bool bYard)
	{
		const FRect Opening = GetOpening(Row);
		AddPanelWithNiche(Shape, GetPanel(/*bGround*/ true), Opening, GroundSlot, bYard ? DoorSlot : FSLMeshShape::GlassSlot);
		AddDoorCase(Shape, Opening.Left, Opening.Top);
		AddDoorLeaf(Shape, Opening.Left + FrameCm, bShop);
		if (bShop)
		{
			// Neben der Tür ein Schaufenster auf einem Sockel.
			constexpr double PlinthCm = 40.0;
			constexpr double PlinthBehindCm = 2.0;
			const double Left = Opening.Left + 2.0 * FrameCm + FDims::DoorWidthCm;
			AddBlock(Shape, { Left, Opening.Right, 0.0, PlinthCm }, -NicheCm - SinkCm, -PlinthBehindCm, TrimSlot);
			AddFrame(Shape, { Left, Opening.Right, PlinthCm, Opening.Top }, Row.PaneCount, 0.0);
		}
		AddOrnaments(Shape, Opening, Row);
	}

	/**
	 * Zieht einen Querschnitt (Tiefe, Höhe) an der Wand entlang.
	 * Auf Gehrung wächst das Teil am Ende um den Abstand zur Wand, passend zur Hausecke.
	 */
	void AddExtrusion(FSLMeshShape& Shape, TConstArrayView<FVector2D> Profile, double LengthCm, bool bMitreStart, bool bMitreEnd, FName Slot, const FTransform& Place = FTransform::Identity)
	{
		TArray<FVector> Start;
		TArray<FVector> End;
		for (const FVector2D& Point : Profile)
		{
			Start.Add(Place.TransformPosition(FVector(bMitreStart ? -Point.X : 0.0, Point.X, Point.Y)));
			End.Add(Place.TransformPosition(FVector(bMitreEnd ? LengthCm + Point.X : LengthCm, Point.X, Point.Y)));
		}
		Shape.AddLoft(Start, End, Slot);
	}

	void AddCornice(FSLMeshShape& Shape, const FSLCorniceRow& Row, bool bCorner)
	{
		const FVector2D Profile[] =
		{
			FVector2D(0.0, -Row.DropCm),
			FVector2D(Row.ProjectionCm - Row.BevelCm, -Row.DropCm),
			FVector2D(Row.ProjectionCm, -Row.DropCm + Row.BevelCm),
			FVector2D(Row.ProjectionCm, Row.RiseCm),
			FVector2D(0.0, Row.RiseCm)
		};
		if (!bCorner)
		{
			AddExtrusion(Shape, Profile, FDims::BayWidthCm, false, false, TrimSlot);
			return;
		}
		// Füllt die Lücke zwischen dem ersten Teil dieser Seite und dem letzten der vorigen.
		AddExtrusion(Shape, Profile, 0.0, true, false, TrimSlot);
		AddExtrusion(Shape, Profile, 0.0, false, true, TrimSlot, FTransform(FRotator(0.0, 90.0, 0.0)));
	}

	void AddParapet(FSLMeshShape& Shape, bool bStart, bool bEnd)
	{
		constexpr double CapOverCm = 4.0;
		constexpr double CapBottomCm = FDims::ParapetHeightCm - 6.0;
		constexpr double CapTopCm = FDims::ParapetHeightCm + 2.0;
		const FVector2D Body[] = { FVector2D(-FDims::WallThicknessCm, 0.0), FVector2D(0.0, 0.0), FVector2D(0.0, CapBottomCm), FVector2D(-FDims::WallThicknessCm, CapBottomCm) };
		const FVector2D Cap[] =
		{
			FVector2D(-FDims::WallThicknessCm - CapOverCm, CapBottomCm), FVector2D(CapOverCm, CapBottomCm),
			FVector2D(CapOverCm, CapTopCm), FVector2D(-FDims::WallThicknessCm - CapOverCm, CapTopCm)
		};
		AddExtrusion(Shape, Body, FDims::BayWidthCm, bStart, bEnd, WallSlot);
		AddExtrusion(Shape, Cap, FDims::BayWidthCm, bStart, bEnd, MetalSlot);
	}

	void AddGable(FSLMeshShape& Shape, FName Part)
	{
		TArray<FVector> Front = FRect{ 0.0, FDims::BayWidthCm, 0.0, FDims::RoofRiseCm }.AtDepth(0.0);
		if (Part == TEXT("Wall_GableRise"))
		{
			Front.RemoveAt(3);
		}
		else if (Part == TEXT("Wall_GableFall"))
		{
			Front.RemoveAt(2);
		}
		AddSlab(Shape, Front, FVector::RightVector, FDims::WallThicknessCm, WallSlot);
	}

	void AddRoofTile(FSLMeshShape& Shape, bool bSlope)
	{
		constexpr double ThicknessCm = 10.0;
		const double RiseCm = bSlope ? FDims::RoofRiseCm : 0.0;
		const TArray<FVector> Top =
		{
			FVector(0.0, 0.0, 0.0), FVector(FDims::BayWidthCm, 0.0, 0.0),
			FVector(FDims::BayWidthCm, -FDims::BayWidthCm, RiseCm), FVector(0.0, -FDims::BayWidthCm, RiseCm)
		};
		AddSlab(Shape, Top, FVector(0.0, RiseCm, FDims::BayWidthCm).GetSafeNormal(), ThicknessCm, bSlope ? RoofSlot : FlatRoofSlot);
	}

	void AddRidge(FSLMeshShape& Shape)
	{
		// Die Unterseite liegt genau auf beiden Dachflächen.
		constexpr double HalfWidthCm = 18.0;
		constexpr double UpCm = 5.0;
		const double DropCm = HalfWidthCm * FDims::RoofRiseCm / FDims::BayWidthCm;
		const FVector2D Profile[] =
		{
			FVector2D(0.0, 0.0), FVector2D(HalfWidthCm, -DropCm), FVector2D(HalfWidthCm, -DropCm + UpCm),
			FVector2D(0.0, UpCm), FVector2D(-HalfWidthCm, -DropCm + UpCm), FVector2D(-HalfWidthCm, -DropCm)
		};
		AddExtrusion(Shape, Profile, FDims::BayWidthCm, false, false, RoofSlot);
	}

	void AddEaves(FSLMeshShape& Shape)
	{
		const FVector2D Gutter[] = { FVector2D(0.0, 0.0), FVector2D(27.0, 0.0), FVector2D(33.0, 6.0), FVector2D(33.0, 14.0), FVector2D(0.0, 14.0) };
		AddExtrusion(Shape, Gutter, FDims::BayWidthCm, false, false, MetalSlot);
	}

	/** Senkrechter Körper mit Umriss im Grundriss. */
	void AddPrism(FSLMeshShape& Shape, const TArray<FVector>& Outline, double BottomCm, double TopCm, FName Slot)
	{
		Shape.AddLoft(Shift(Outline, FVector(0.0, 0.0, BottomCm)), Shift(Outline, FVector(0.0, 0.0, TopCm)), Slot);
	}

	void AddDownpipe(FSLMeshShape& Shape)
	{
		constexpr double RadiusCm = 5.0;
		constexpr int32 CornerCount = 8;
		const FVector Center(11.0, 7.0, 0.0);
		TArray<FVector> Outline;
		for (int32 Corner = 0; Corner < CornerCount; ++Corner)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Corner / CornerCount;
			Outline.Add(Center + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * RadiusCm);
		}
		// Etwas tiefer als die Geschosse, sonst läge das obere Ende genau in einem Flachdach nebenan.
		constexpr double DownCm = 2.0;
		AddPrism(Shape, Outline, -DownCm, FDims::FloorHeightCm - DownCm, MetalSlot);
		// Schelle zur Wand
		Shape.AddBox(FBox(FVector(4.0, -SinkCm, 155.0), FVector(18.0, 13.0, 159.0)), MetalSlot);
	}

	void AddChimney(FSLMeshShape& Shape)
	{
		const double Middle = FDims::BayWidthCm / 2.0;
		Shape.AddBox(FBox(FVector(Middle - 35.0, -25.0, -60.0), FVector(Middle + 35.0, 25.0, 110.0)), WallSlot);
		Shape.AddBox(FBox(FVector(Middle - 41.0, -31.0, 104.0), FVector(Middle + 41.0, 31.0, 116.0)), TrimSlot);
		for (const double Offset : { -16.0, 16.0 })
		{
			Shape.AddBox(FBox(FVector(Middle + Offset - 9.0, -9.0, 115.0), FVector(Middle + Offset + 9.0, 9.0, 145.0)), RoofSlot);
		}
	}

	void AddRoofVent(FSLMeshShape& Shape)
	{
		const FVector Middle(FDims::BayWidthCm / 2.0, -FDims::BayWidthCm / 2.0, 0.0);
		Shape.AddBox(FBox(Middle + FVector(-40.0, -40.0, -SinkCm), Middle + FVector(40.0, 40.0, 55.0)), MetalSlot);
		Shape.AddBox(FBox(Middle + FVector(-46.0, -46.0, 65.0), Middle + FVector(46.0, 46.0, 70.0)), MetalSlot);
		Shape.AddBox(FBox(Middle + FVector(-30.0, -30.0, 54.0), Middle + FVector(30.0, 30.0, 66.0)), MetalSlot);
	}

	void AddAwning(FSLMeshShape& Shape)
	{
		constexpr double SideCm = 15.0;
		// Schräges Tuch und Volant treffen sich in einer gemeinsamen Schnittfläche.
		const FVector2D Cloth[] = { FVector2D(0.0, 0.0), FVector2D(0.0, -4.0), FVector2D(86.0, -34.0), FVector2D(90.0, -30.0) };
		const FVector2D Valance[] = { FVector2D(86.0, -34.0), FVector2D(86.0, -46.0), FVector2D(90.0, -46.0), FVector2D(90.0, -30.0) };
		// Knapp über der Einfassung des Schaufensters
		const FTransform Place(FVector(SideCm, 0.0, 2.0));
		AddExtrusion(Shape, Cloth, FDims::BayWidthCm - 2.0 * SideCm, false, false, FabricSlot, Place);
		AddExtrusion(Shape, Valance, FDims::BayWidthCm - 2.0 * SideCm, false, false, FabricSlot, Place);
	}

	/** Querschnitt des Bordsteins (Tiefe, Höhe) mit gebrochener Kante zur Fahrbahn bei Tiefe 0. */
	TArray<FVector2D> GetCurbProfile(double TopCm)
	{
		constexpr double BevelCm = 2.0;
		return
		{
			FVector2D(-FStreet::CurbWidthCm, -FDims::FootingCm), FVector2D(0.0, -FDims::FootingCm), FVector2D(0.0, TopCm - BevelCm),
			FVector2D(-BevelCm, TopCm), FVector2D(-FStreet::CurbWidthCm, TopCm)
		};
	}

	TArray<FVector2D> GetSidewalkProfile(double TopCm)
	{
		return
		{
			FVector2D(-FStreet::SidewalkWidthCm, -FDims::FootingCm), FVector2D(-FStreet::CurbWidthCm, -FDims::FootingCm),
			FVector2D(-FStreet::CurbWidthCm, TopCm), FVector2D(-FStreet::SidewalkWidthCm, TopCm)
		};
	}

	/** Körper zwischen zwei Querschnitten entlang der Straße. */
	void AddProfileRun(FSLMeshShape& Shape, const TArray<FVector2D>& Start, const TArray<FVector2D>& End, double LengthCm, FName Slot)
	{
		TArray<FVector> StartPoints;
		TArray<FVector> EndPoints;
		for (int32 Index = 0; Index < Start.Num(); ++Index)
		{
			StartPoints.Add(FVector(0.0, Start[Index].X, Start[Index].Y));
			EndPoints.Add(FVector(LengthCm, End[Index].X, End[Index].Y));
		}
		Shape.AddLoft(StartPoints, EndPoints, Slot);
	}

	/** Gehweg samt Bordstein, dessen Höhe sich über die Länge ändern darf. */
	void AddSidewalkRun(FSLMeshShape& Shape, double StartTopCm, double EndTopCm)
	{
		const double LengthCm = FStreet::SidewalkLengthCm;
		AddProfileRun(Shape, GetCurbProfile(StartTopCm), GetCurbProfile(EndTopCm), LengthCm, CurbSlot);
		AddProfileRun(Shape, GetSidewalkProfile(StartTopCm), GetSidewalkProfile(EndTopCm), LengthCm, SidewalkSlot);
		TArray<FVector>& Hull = Shape.Hulls.AddDefaulted_GetRef();
		for (const double Y : { -FStreet::SidewalkWidthCm, 0.0 })
		{
			Hull.Append({ FVector(0.0, Y, -FDims::FootingCm), FVector(0.0, Y, StartTopCm), FVector(LengthCm, Y, -FDims::FootingCm), FVector(LengthCm, Y, EndTopCm) });
		}
	}

	/** Punkt auf dem Viertelkreis der Blockecke. Schritt 0 schließt an die vorige Seite an. */
	FVector GetArcPoint(const FVector& Center, double RadiusCm, int32 Step)
	{
		const double Angle = UE_DOUBLE_PI - UE_DOUBLE_HALF_PI * Step / ArcSegments;
		return Center + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * RadiusCm;
	}

	TArray<FVector> GetArc(const FVector& Apex, const FVector& Center, double RadiusCm)
	{
		TArray<FVector> Outline = { Apex };
		for (int32 Step = 0; Step <= ArcSegments; ++Step)
		{
			Outline.Add(GetArcPoint(Center, RadiusCm, Step));
		}
		return Outline;
	}

	void AddCurbCorner(FSLMeshShape& Shape)
	{
		const FVector Center(FStreet::SidewalkWidthCm, -FStreet::SidewalkWidthCm, 0.0);
		const TArray<FVector2D> Profile = GetCurbProfile(FStreet::CurbHeightCm);
		const auto GetSection = [&](int32 Step)
		{
			TArray<FVector> Section;
			for (const FVector2D& Point : Profile)
			{
				Section.Add(GetArcPoint(Center, FStreet::SidewalkWidthCm + Point.X, Step) + FVector(0.0, 0.0, Point.Y));
			}
			return Section;
		};
		for (int32 Step = 0; Step < ArcSegments; ++Step)
		{
			Shape.AddLoft(GetSection(Step), GetSection(Step + 1), CurbSlot, Step == 0 ? CurbSlot : FName(), Step == ArcSegments - 1 ? CurbSlot : FName());
		}
	}

	void AddSidewalkCorner(FSLMeshShape& Shape)
	{
		const FVector Center(FStreet::SidewalkWidthCm, -FStreet::SidewalkWidthCm, 0.0);
		AddPrism(Shape, GetArc(Center, Center, FStreet::SidewalkWidthCm - FStreet::CurbWidthCm), -FDims::FootingCm, FStreet::CurbHeightCm, SidewalkSlot);
		// Die Kollision schließt den Bordstein ein, Curb_Corner hat keine eigene.
		const TArray<FVector> Outline = GetArc(Center, Center, FStreet::SidewalkWidthCm);
		TArray<FVector>& Hull = Shape.Hulls.AddDefaulted_GetRef();
		Hull.Append(Shift(Outline, FVector(0.0, 0.0, -FDims::FootingCm)));
		Hull.Append(Shift(Outline, FVector(0.0, 0.0, FStreet::CurbHeightCm)));
	}

	/** Rechteck im Grundriss. */
	TArray<FVector> GetPlan(double Left, double Right, double Front, double Back)
	{
		return { FVector(Left, Front, 0.0), FVector(Right, Front, 0.0), FVector(Right, Back, 0.0), FVector(Left, Back, 0.0) };
	}

	void AddOuterCorner(FSLMeshShape& Shape)
	{
		const double Width = FStreet::SidewalkWidthCm;
		const double Length = Width + FStreet::OuterCornerArmCm;
		const double Slab = Width - FStreet::CurbWidthCm;
		const double Bottom = -FDims::FootingCm;
		const double Top = FStreet::CurbHeightCm;
		// Das Eckquadrat hat Punkte dort, wo Bordstein und Gehweg der Schenkel anstoßen.
		const TArray<FVector> Square =
		{
			FVector(0.0, 0.0, 0.0), FVector(Width, 0.0, 0.0), FVector(Width, -Slab, 0.0), FVector(Width, -Width, 0.0),
			FVector(Slab, -Width, 0.0), FVector(0.0, -Width, 0.0)
		};
		AddPrism(Shape, Square, Bottom, Top, SidewalkSlot);
		AddPrism(Shape, GetPlan(Width, Length, 0.0, -Slab), Bottom, Top, SidewalkSlot);
		AddPrism(Shape, GetPlan(0.0, Slab, -Width, -Length), Bottom, Top, SidewalkSlot);

		// Bordsteine beider Schenkel, ihre Kante zeigt zum Block.
		const TArray<FVector2D> Profile = GetCurbProfile(Top);
		TArray<FVector> Sections[4];
		for (const FVector2D& Point : Profile)
		{
			const double Across = Width + Point.X;
			Sections[0].Add(FVector(Width, -Across, Point.Y));
			Sections[1].Add(FVector(Length, -Across, Point.Y));
			Sections[2].Add(FVector(Across, -Width, Point.Y));
			Sections[3].Add(FVector(Across, -Length, Point.Y));
		}
		Shape.AddLoft(Sections[0], Sections[1], CurbSlot);
		Shape.AddLoft(Sections[2], Sections[3], CurbSlot);
		Shape.AddHull(FBox(FVector(0.0, -Width, Bottom), FVector(Length, 0.0, Top)));
		Shape.AddHull(FBox(FVector(0.0, -Length, Bottom), FVector(Width, -Width, Top)));
	}

	void AddRoadStraight(FSLMeshShape& Shape)
	{
		const double Length = FStreet::RoadLengthCm;
		const double DashStart = Length / 4.0;
		const double DashEnd = Length * 3.0 / 4.0;
		const double Middle = FStreet::RoadWidthCm / 2.0;
		const double Half = MarkingCm / 2.0;
		const auto AddStrip = [&Shape](const TArray<FVector>& Outline, FName Slot) { AddPrism(Shape, Outline, -FDims::FootingCm, 0.0, Slot); };

		// Markierung und Asphalt liegen nebeneinander statt übereinander, deshalb flimmert nichts.
		AddStrip(GetPlan(0.0, Length, 0.0, -FStreet::ParkingWidthCm + Half), AsphaltSlot);
		AddStrip(GetPlan(0.0, Length, -FStreet::ParkingWidthCm + Half, -FStreet::ParkingWidthCm - Half), MarkingSlot);
		TArray<FVector> Lane = GetPlan(0.0, Length, -FStreet::ParkingWidthCm - Half, -Middle + Half);
		Lane.Insert({ FVector(DashEnd, -Middle + Half, 0.0), FVector(DashStart, -Middle + Half, 0.0) }, 3);
		AddStrip(Lane, AsphaltSlot);
		AddStrip(GetPlan(0.0, DashStart, -Middle + Half, -Middle - Half), AsphaltSlot);
		AddStrip(GetPlan(DashStart, DashEnd, -Middle + Half, -Middle - Half), MarkingSlot);
		AddStrip(GetPlan(DashEnd, Length, -Middle + Half, -Middle - Half), AsphaltSlot);
		Lane = GetPlan(0.0, Length, -Middle - Half, -FStreet::RoadWidthCm + FStreet::ParkingWidthCm + Half);
		Lane.Insert({ FVector(DashStart, -Middle - Half, 0.0), FVector(DashEnd, -Middle - Half, 0.0) }, 1);
		AddStrip(Lane, AsphaltSlot);
		AddStrip(GetPlan(0.0, Length, -FStreet::RoadWidthCm + FStreet::ParkingWidthCm + Half, -FStreet::RoadWidthCm + FStreet::ParkingWidthCm - Half), MarkingSlot);
		AddStrip(GetPlan(0.0, Length, -FStreet::RoadWidthCm + FStreet::ParkingWidthCm - Half, -FStreet::RoadWidthCm), AsphaltSlot);
		Shape.AddHull(FBox(FVector(0.0, -FStreet::RoadWidthCm, -FDims::FootingCm), FVector(Length, 0.0, 0.0)));
	}

	void AddRoadCorner(FSLMeshShape& Shape)
	{
		const double Width = FStreet::RoadWidthCm;
		const double Reach = Width + FStreet::SidewalkWidthCm;
		AddPrism(Shape, GetPlan(0.0, Width, 0.0, -Width), -FDims::FootingCm, 0.0, AsphaltSlot);
		// Rest bis zum runden Bordstein der Blockecke
		AddPrism(Shape, GetArc(FVector(Width, -Width, 0.0), FVector(Reach, -Reach, 0.0), FStreet::SidewalkWidthCm), -FDims::FootingCm, 0.0, AsphaltSlot);
		Shape.AddHull(FBox(FVector(0.0, -Width, -FDims::FootingCm), FVector(Width, 0.0, 0.0)));
		Shape.AddHull(FBox(FVector(Width, -Reach, -FDims::FootingCm), FVector(Reach, -Width, 0.0)));
	}

	/** Teile, die es nur einmal gibt. false bei unbekanntem Namen. */
	bool AddSharedPart(FSLMeshShape& Shape, FName Part)
	{
		const FString Name = Part.ToString();
		if (Name == TEXT("Wall_Ground") || Name == TEXT("Wall_Blank"))
		{
			const bool bGround = Name == TEXT("Wall_Ground");
			AddSlab(Shape, GetPanel(bGround).AtDepth(0.0), FVector::RightVector, FDims::WallThicknessCm, bGround ? GroundSlot : WallSlot);
		}
		else if (Name.StartsWith(TEXT("Parapet")))
		{
			AddParapet(Shape, Name == TEXT("Parapet_Start"), Name == TEXT("Parapet_End"));
		}
		else if (Name.StartsWith(TEXT("Wall_Gable")))
		{
			AddGable(Shape, Part);
		}
		else if (Name == TEXT("Roof_Flat") || Name == TEXT("Roof_Slope"))
		{
			AddRoofTile(Shape, Name == TEXT("Roof_Slope"));
		}
		else if (Name == TEXT("Roof_Eaves"))
		{
			AddEaves(Shape);
		}
		else if (Name == TEXT("Roof_Ridge"))
		{
			AddRidge(Shape);
		}
		else if (Name == TEXT("Chimney"))
		{
			AddChimney(Shape);
		}
		else if (Name == TEXT("RoofVent"))
		{
			AddRoofVent(Shape);
		}
		else if (Name == TEXT("Downpipe"))
		{
			AddDownpipe(Shape);
		}
		else if (Name == TEXT("Awning"))
		{
			AddAwning(Shape);
		}
		else if (Name == TEXT("Sign"))
		{
			AddBlock(Shape, { 20.0, FDims::BayWidthCm - 20.0, 0.0, 40.0 }, -SinkCm, 8.0, SignSlot);
		}
		else
		{
			return false;
		}
		return true;
	}

	bool AddStreetPart(FSLMeshShape& Shape, FName Part)
	{
		const FString Name = Part.ToString();
		const double Length = FStreet::SidewalkLengthCm;
		if (Name == TEXT("Curb"))
		{
			const TArray<FVector2D> Profile = GetCurbProfile(FStreet::CurbHeightCm);
			AddProfileRun(Shape, Profile, Profile, Length, CurbSlot);
			Shape.AddHull(FBox(FVector(0.0, -FStreet::CurbWidthCm, -FDims::FootingCm), FVector(Length, 0.0, FStreet::CurbHeightCm)));
		}
		else if (Name == TEXT("Sidewalk"))
		{
			const FBox Box(FVector(0.0, FStreet::CurbWidthCm - FStreet::SidewalkWidthCm, -FDims::FootingCm), FVector(Length, 0.0, FStreet::CurbHeightCm));
			Shape.AddBox(Box, SidewalkSlot);
			Shape.AddHull(Box);
		}
		else if (Name == TEXT("Sidewalk_Lowered"))
		{
			AddSidewalkRun(Shape, FStreet::LoweredCurbHeightCm, FStreet::LoweredCurbHeightCm);
		}
		else if (Name == TEXT("Sidewalk_RampDown"))
		{
			AddSidewalkRun(Shape, FStreet::CurbHeightCm, FStreet::LoweredCurbHeightCm);
		}
		else if (Name == TEXT("Sidewalk_RampUp"))
		{
			AddSidewalkRun(Shape, FStreet::LoweredCurbHeightCm, FStreet::CurbHeightCm);
		}
		else if (Name == TEXT("Sidewalk_Corner"))
		{
			AddSidewalkCorner(Shape);
		}
		else if (Name == TEXT("Sidewalk_OuterCorner"))
		{
			AddOuterCorner(Shape);
		}
		else if (Name == TEXT("Curb_Corner"))
		{
			AddCurbCorner(Shape);
		}
		else if (Name == TEXT("Road_Straight"))
		{
			AddRoadStraight(Shape);
		}
		else if (Name == TEXT("Road_Corner"))
		{
			AddRoadCorner(Shape);
		}
		else if (Name == TEXT("Yard"))
		{
			const FBox Box(FVector(0.0, -FStreet::YardTileCm, -FDims::FootingCm), FVector(FStreet::YardTileCm, 0.0, FStreet::CurbHeightCm));
			Shape.AddBox(Box, YardSlot);
			Shape.AddHull(Box);
		}
		else
		{
			return false;
		}
		return true;
	}
}

FSLMeshShape FSLPartShapes::Make(FName Part, const USLPartShapeTable& Table)
{
	FSLMeshShape Shape;
	const FString Name = Part.ToString();
	const bool bCorniceCorner = Name.StartsWith(TEXT("Cornice_")) && Name.EndsWith(TEXT("Corner"));
	const FName CorniceName = bCorniceCorner ? FName(*Name.LeftChop(6)) : Part;
	if (const FSLOpeningRow* const Opening = Table.FindOpening(Part))
	{
		if (Name.StartsWith(TEXT("Door_")))
		{
			AddDoor(Shape, *Opening, Name.EndsWith(TEXT("_Shop")), Name == TEXT("Door_Yard"));
		}
		else
		{
			AddWindow(Shape, *Opening, Name.EndsWith(TEXT("_Ground")) || Name.EndsWith(TEXT("_Shop")));
		}
	}
	else if (const FSLCorniceRow* const Cornice = Table.FindCornice(CorniceName))
	{
		AddCornice(Shape, *Cornice, bCorniceCorner);
	}
	else if (!AddSharedPart(Shape, Part) && !AddStreetPart(Shape, Part))
	{
		UE_LOG(LogSLEditor, Error, TEXT("Fuer das Bauteil %s gibt es keine Form"), *Name);
	}
	return Shape;
}
