#include "SLFacadeBuilder.h"

#include "Math/RandomStream.h"
#include "SLBuildingDef.h"
#include "SLPartCatalog.h"

namespace
{
	using FDims = FSLBuildingDims;

	/** Fensterzimmer im Material M_WindowInterior. */
	constexpr float RoomCount = 8.0f;

	/** Unterkante des Ladenschilds, zwischen Schaufenster und Gesims. */
	constexpr double SignHeightCm = 264.0;

	/** Mitte der Schrift über der Unterkante und knapp vor dem 8 cm tiefen Schild. */
	constexpr double SignTextUpCm = 20.0;
	constexpr double SignTextOutCm = 8.5;

	/** Setzt Teile auf die vier Seiten eines Gebäudes. */
	class FFacadeWriter
	{
	public:
		FFacadeWriter(const USLBuildingDef& Def, int32 Seed)
			: Random(Seed)
			, Style(Def.Style)
			, WidthCm(Def.GetWidthCm())
			, DepthCm(Def.GetDepthCm())
			, WallHeightCm(Def.GetWallHeightCm())
		{
		}

		/** InsideCm verschiebt das Teil ins Gebäude hinein. */
		void Add(int32 Side, double AlongCm, double HeightCm, FName Part, float RoomSeed = 0.0f, double InsideCm = 0.0)
		{
			const FTransform Frame = FSLRectSides::GetFrame(Side, WidthCm, DepthCm);
			FSLPlacedPart& Placed = Facade.Parts.AddDefaulted_GetRef();
			Placed.Part = Part;
			Placed.Transform = FTransform(FVector(AlongCm, -InsideCm, HeightCm)) * Frame;
			Placed.RoomSeed = RoomSeed;
			// Die Textur läuft um das ganze Haus und auf dem Dach der Schräge nach. In der Textur zeigt V nach unten.
			const double SideStartCm = Side / 2 * (WidthCm + DepthCm) + (Side % 2) * WidthCm;
			const double UpCm = InsideCm > 0.0 ? WallHeightCm + FMath::Sqrt(FMath::Square(InsideCm) + FMath::Square(HeightCm - WallHeightCm)) : HeightCm;
			Placed.UvOffsetM = FVector2f(FVector2D(SideStartCm + AlongCm, -UpCm) / 100.0);
		}

		void AddStyled(int32 Side, double AlongCm, double HeightCm, const TCHAR* Group, const TCHAR* Variant)
		{
			Add(Side, AlongCm, HeightCm, FSLPartCatalog::MakeName(Group, Style, Variant));
		}

		/** Fassadenteil mit Glas. Jedes Fenster bekommt ein eigenes Zimmer. */
		void AddGlazed(int32 Side, double AlongCm, double HeightCm, const TCHAR* Group, const TCHAR* Variant)
		{
			Add(Side, AlongCm, HeightCm, FSLPartCatalog::MakeName(Group, Style, Variant), static_cast<float>(Random.FRandRange(0.0f, RoomCount)));
		}

		FRandomStream Random;
		FSLFacade Facade;

	private:
		ESLBuildingStyle Style;
		double WidthCm;
		double DepthCm;
		double WallHeightCm;
	};

	/** Entscheidungen, die für das ganze Gebäude gelten. */
	struct FDesign
	{
		FDesign(const USLBuildingDef& Def, const FRandomStream& Random)
			: Sides{ ESLFacadeSide::Street, Def.RightSide, ESLFacadeSide::Yard, Def.LeftSide }
			, bShop(!Def.SignText.IsEmpty())
		{
			static const TCHAR* const Variants[] = { TEXT("A"), TEXT("B"), TEXT("C") };
			const int32 Main = Random.RandHelper(3);
			MainWindow = Variants[Main];
			AccentWindow = Variants[(Main + 1 + Random.RandHelper(2)) % 3];
			AccentStep = 2 + Random.RandHelper(3);
			AccentStart = Random.RandHelper(AccentStep);
			MainDoorBay = Random.RandHelper(Def.BayCount);
			ShopDoorBay = bShop ? (MainDoorBay + 1 + Random.RandHelper(Def.BayCount - 1)) % Def.BayCount : INDEX_NONE;
			YardDoorBay = Random.RandHelper(Def.BayCount);
			bAwnings = bShop && Random.RandHelper(2) == 0;
		}

		/** Fenster stehen in Spalten übereinander, jede zweite bis vierte Spalte weicht ab. */
		const TCHAR* GetWindow(int32 Bay) const { return Bay % AccentStep == AccentStart ? AccentWindow : MainWindow; }

		bool IsStreet(int32 Side) const { return Sides[Side % FSLRectSides::Count] == ESLFacadeSide::Street; }

		ESLFacadeSide Sides[FSLRectSides::Count];
		bool bShop;
		bool bAwnings = false;
		const TCHAR* MainWindow = nullptr;
		const TCHAR* AccentWindow = nullptr;
		int32 AccentStep = 2;
		int32 AccentStart = 0;
		int32 MainDoorBay = 0;
		int32 ShopDoorBay = INDEX_NONE;
		int32 YardDoorBay = 0;
	};

	void AddGroundPanel(FFacadeWriter& Writer, const FDesign& Design, int32 Side, int32 Bay)
	{
		const double AlongCm = Bay * FDims::BayWidthCm;
		if (Design.Sides[Side] == ESLFacadeSide::Party)
		{
			Writer.Add(Side, AlongCm, 0.0, TEXT("Wall_Ground"));
		}
		else if (Design.Sides[Side] == ESLFacadeSide::Yard)
		{
			if (Side == 2 && Bay == Design.YardDoorBay)
			{
				Writer.Add(Side, AlongCm, 0.0, TEXT("Door_Yard"));
			}
			else
			{
				Writer.AddGlazed(Side, AlongCm, 0.0, TEXT("Window"), TEXT("Ground"));
			}
		}
		else if (Side == 0 && Bay == Design.MainDoorBay)
		{
			Writer.AddGlazed(Side, AlongCm, 0.0, TEXT("Door"), TEXT("Main"));
		}
		else if (Side == 0 && Bay == Design.ShopDoorBay)
		{
			Writer.AddGlazed(Side, AlongCm, 0.0, TEXT("Door"), TEXT("Shop"));
			Writer.Add(Side, AlongCm, SignHeightCm, TEXT("Sign"));
			const FVector SignCenter(AlongCm + FDims::BayWidthCm / 2.0, SignTextOutCm, SignHeightCm + SignTextUpCm);
			Writer.Facade.Sign = FTransform(FRotator(0.0, 90.0, 0.0), SignCenter);
		}
		else if (Design.bShop)
		{
			Writer.AddGlazed(Side, AlongCm, 0.0, TEXT("Window"), TEXT("Shop"));
			if (Design.bAwnings)
			{
				Writer.Add(Side, AlongCm, SignHeightCm, TEXT("Awning"));
			}
		}
		else
		{
			Writer.AddGlazed(Side, AlongCm, 0.0, TEXT("Window"), TEXT("Ground"));
		}
	}

	void AddWalls(FFacadeWriter& Writer, const FDesign& Design, const USLBuildingDef& Def, int32 Side, int32 SideBayCount)
	{
		for (int32 Bay = 0; Bay < SideBayCount; ++Bay)
		{
			const double AlongCm = Bay * FDims::BayWidthCm;
			AddGroundPanel(Writer, Design, Side, Bay);
			for (int32 Floor = 1; Floor < Def.FloorCount; ++Floor)
			{
				const double HeightCm = Floor * FDims::FloorHeightCm;
				if (Design.Sides[Side] == ESLFacadeSide::Party)
				{
					Writer.Add(Side, AlongCm, HeightCm, TEXT("Wall_Blank"));
				}
				else
				{
					Writer.AddGlazed(Side, AlongCm, HeightCm, TEXT("Window"), Design.IsStreet(Side) ? Design.GetWindow(Bay) : TEXT("A"));
				}
			}
			if (Design.IsStreet(Side))
			{
				Writer.AddStyled(Side, AlongCm, FDims::FloorHeightCm, TEXT("Cornice"), TEXT("Floor"));
				Writer.AddStyled(Side, AlongCm, Def.GetWallHeightCm(), TEXT("Cornice"), TEXT("Top"));
			}
		}

		// Die Ecke am linken Ende gehört zu dieser Seite und zur vorigen.
		if (Design.IsStreet(Side) && Design.IsStreet(Side + FSLRectSides::Count - 1))
		{
			Writer.AddStyled(Side, 0.0, FDims::FloorHeightCm, TEXT("Cornice"), TEXT("FloorCorner"));
			Writer.AddStyled(Side, 0.0, Def.GetWallHeightCm(), TEXT("Cornice"), TEXT("TopCorner"));
		}
		if (Design.Sides[Side] == ESLFacadeSide::Yard)
		{
			for (int32 Floor = 0; Floor < Def.FloorCount; ++Floor)
			{
				Writer.Add(Side, 0.0, Floor * FDims::FloorHeightCm, TEXT("Downpipe"));
			}
		}
	}

	void AddFlatRoof(FFacadeWriter& Writer, const USLBuildingDef& Def)
	{
		const double TopCm = Def.GetWallHeightCm();
		for (int32 Side = 0; Side < FSLRectSides::Count; ++Side)
		{
			const int32 SideBayCount = Side % 2 == 0 ? Def.BayCount : Def.DepthBayCount;
			for (int32 Bay = 0; Bay < SideBayCount; ++Bay)
			{
				Writer.Add(Side, Bay * FDims::BayWidthCm, TopCm, Bay == 0 ? TEXT("Parapet_Start") : Bay == SideBayCount - 1 ? TEXT("Parapet_End") : TEXT("Parapet"));
			}
		}
		for (int32 Bay = 0; Bay < Def.BayCount; ++Bay)
		{
			for (int32 Row = 0; Row < Def.DepthBayCount; ++Row)
			{
				Writer.Add(0, Bay * FDims::BayWidthCm, TopCm, TEXT("Roof_Flat"), 0.0f, Row * FDims::BayWidthCm);
			}
		}
		const int32 VentBay = Writer.Random.RandHelper(Def.BayCount);
		const int32 VentRow = Writer.Random.RandHelper(Def.DepthBayCount);
		Writer.Add(0, VentBay * FDims::BayWidthCm, TopCm, TEXT("RoofVent"), 0.0f, VentRow * FDims::BayWidthCm);
	}

	void AddGableRoof(FFacadeWriter& Writer, const USLBuildingDef& Def)
	{
		const double TopCm = Def.GetWallHeightCm();
		const int32 HalfRows = Def.DepthBayCount / 2;
		for (const int32 Side : { 0, 2 })
		{
			for (int32 Bay = 0; Bay < Def.BayCount; ++Bay)
			{
				const double AlongCm = Bay * FDims::BayWidthCm;
				Writer.Add(Side, AlongCm, TopCm, TEXT("Roof_Eaves"));
				for (int32 Row = 0; Row < HalfRows; ++Row)
				{
					Writer.Add(Side, AlongCm, TopCm + Row * FDims::RoofRiseCm, TEXT("Roof_Slope"), 0.0f, Row * FDims::BayWidthCm);
				}
			}
		}
		for (const int32 Side : { 1, 3 })
		{
			for (int32 Bay = 0; Bay < Def.DepthBayCount; ++Bay)
			{
				const bool bRising = Bay < HalfRows;
				const int32 FillCount = bRising ? Bay : Def.DepthBayCount - 1 - Bay;
				for (int32 Fill = 0; Fill < FillCount; ++Fill)
				{
					Writer.Add(Side, Bay * FDims::BayWidthCm, TopCm + Fill * FDims::RoofRiseCm, TEXT("Wall_GableFill"));
				}
				Writer.Add(Side, Bay * FDims::BayWidthCm, TopCm + FillCount * FDims::RoofRiseCm, bRising ? TEXT("Wall_GableRise") : TEXT("Wall_GableFall"));
			}
		}

		const double RidgeCm = TopCm + HalfRows * FDims::RoofRiseCm;
		const double RidgeInsideCm = HalfRows * FDims::BayWidthCm;
		for (int32 Bay = 0; Bay < Def.BayCount; ++Bay)
		{
			Writer.Add(0, Bay * FDims::BayWidthCm, RidgeCm, TEXT("Roof_Ridge"), 0.0f, RidgeInsideCm);
		}
		Writer.Add(0, Writer.Random.RandHelper(Def.BayCount) * FDims::BayWidthCm, RidgeCm, TEXT("Chimney"), 0.0f, RidgeInsideCm);
	}

	/** Achsparallele Fläche in cm. */
	struct FArea
	{
		FVector2D Min;
		FVector2D Max;
	};

	/** Meldet Streifen der Zielfläche, die von keiner oder von zwei Flächen bedeckt sind. */
	void FindUncovered(const TArray<FArea>& Areas, const FVector2D& Size, double MaxGapCm, const FString& Place, TArray<FString>& OutProblems)
	{
		TArray<double> Edges = { 0.0, Size.Y };
		for (const FArea& Area : Areas)
		{
			Edges.Add(Area.Min.Y);
			Edges.Add(Area.Max.Y);
		}
		Edges.Sort();

		for (int32 Index = 0; Index + 1 < Edges.Num(); ++Index)
		{
			const double Low = Edges[Index];
			const double High = Edges[Index + 1];
			if (High - Low <= MaxGapCm || Low < 0.0 || High > Size.Y)
			{
				continue;
			}
			// In diesem Streifen beginnt und endet keine Fläche, also genügt eine Reihe von Intervallen.
			TArray<FArea> Row = Areas.FilterByPredicate([Low, High](const FArea& Area) { return Area.Min.Y <= Low && Area.Max.Y >= High; });
			Row.Sort([](const FArea& Left, const FArea& Right) { return Left.Min.X < Right.Min.X; });
			Row.Add({ FVector2D(Size.X, Low), FVector2D(Size.X, High) });
			double CoveredTo = 0.0;
			for (const FArea& Area : Row)
			{
				if (FMath::Abs(Area.Min.X - CoveredTo) > MaxGapCm)
				{
					OutProblems.Add(FString::Printf(TEXT("%s: %s von %.0f bis %.0f cm in Hoehe oder Tiefe %.0f bis %.0f cm"), *Place,
						Area.Min.X > CoveredTo ? TEXT("Luecke") : TEXT("Ueberlappung"), FMath::Min(CoveredTo, Area.Min.X), FMath::Max(CoveredTo, Area.Min.X), Low, High));
				}
				CoveredTo = Area.Max.X;
			}
		}
	}

	/** Lage der Teile einer Art in der Ebene einer Seite. */
	TArray<FArea> CollectInSide(const FSLFacade& Facade, const FTransform& Frame, ESLPartKind Kind, double MaxGapCm)
	{
		TArray<FArea> Areas;
		for (const FSLPlacedPart& Placed : Facade.Parts)
		{
			const FSLPartInfo* const Info = FSLPartCatalog::Find(Placed.Part);
			const FTransform Local = Placed.Transform.GetRelativeTransform(Frame);
			const FVector Origin = Local.GetLocation();
			const bool bSameDirection = Local.GetRotation().RotateVector(FVector::ForwardVector).X > 0.99;
			if (Info != nullptr && Info->Kind == Kind && bSameDirection && FMath::Abs(Origin.Y) <= MaxGapCm)
			{
				Areas.Add({ FVector2D(Origin.X, Origin.Z), FVector2D(Origin.X + Info->SizeCm.X, Origin.Z + Info->SizeCm.Z) });
			}
		}
		return Areas;
	}

	/** Prüft den Giebel punktweise, weil seine Teile schräg sind. */
	void FindGableGaps(const USLBuildingDef& Def, const FSLFacade& Facade, int32 Side, const FTransform& Frame, double MaxGapCm, TArray<FString>& OutProblems)
	{
		constexpr double StepCm = 10.0;
		const double TopCm = Def.GetWallHeightCm();
		const double SlopeFactor = FDims::RoofRiseCm / FDims::BayWidthCm;
		const double DepthCm = Def.GetDepthCm();
		const TArray<FSLPlacedPart> GableParts = Facade.Parts.FilterByPredicate([](const FSLPlacedPart& Placed)
		{
			const FSLPartInfo* const Info = FSLPartCatalog::Find(Placed.Part);
			return Info != nullptr && Info->Kind == ESLPartKind::Gable;
		});
		for (double Along = StepCm / 2.0; Along < DepthCm; Along += StepCm)
		{
			const double GableCm = FMath::Min(Along, DepthCm - Along) * SlopeFactor;
			for (double Height = 0.0; Height < GableCm - MaxGapCm; Height += StepCm)
			{
				const bool bCovered = GableParts.ContainsByPredicate([&](const FSLPlacedPart& Placed)
				{
					const FVector Point = Placed.Transform.InverseTransformPosition(Frame.TransformPosition(FVector(Along, 0.0, TopCm + Height)));
					const FVector SizeCm = FSLPartCatalog::Find(Placed.Part)->SizeCm;
					if (FMath::Abs(Point.Y) > MaxGapCm || Point.X < 0.0 || Point.X > SizeCm.X || Point.Z < 0.0)
					{
						return false;
					}
					const double LimitCm = Placed.Part == TEXT("Wall_GableRise") ? Point.X * SlopeFactor
						: Placed.Part == TEXT("Wall_GableFall") ? (SizeCm.X - Point.X) * SlopeFactor : SizeCm.Z;
					return Point.Z <= LimitCm + MaxGapCm;
				});
				if (!bCovered)
				{
					OutProblems.Add(FString::Printf(TEXT("Giebel Seite %d: Luecke bei %.0f cm, %.0f cm ueber der Traufe"), Side, Along, Height));
					return;
				}
			}
		}
	}
}

FSLFacade USLFacadeBuilder::Build(const USLBuildingDef& Def, int32 Seed)
{
	FFacadeWriter Writer(Def, Seed);
	const FDesign Design(Def, Writer.Random);
	for (int32 Side = 0; Side < FSLRectSides::Count; ++Side)
	{
		AddWalls(Writer, Design, Def, Side, Side % 2 == 0 ? Def.BayCount : Def.DepthBayCount);
	}
	if (Def.RoofType == ESLRoofType::Gable)
	{
		AddGableRoof(Writer, Def);
	}
	else
	{
		AddFlatRoof(Writer, Def);
	}
	return MoveTemp(Writer.Facade);
}

TArray<FString> USLFacadeBuilder::FindGaps(const USLBuildingDef& Def, const FSLFacade& Facade, double MaxGapCm)
{
	TArray<FString> Problems;
	const bool bGable = Def.RoofType == ESLRoofType::Gable;
	const double WallCm = Def.GetWallHeightCm() + (bGable ? 0.0 : FDims::ParapetHeightCm);
	for (int32 Side = 0; Side < FSLRectSides::Count; ++Side)
	{
		const FTransform Frame = FSLRectSides::GetFrame(Side, Def.GetWidthCm(), Def.GetDepthCm());
		const double LengthCm = FSLRectSides::GetLengthCm(Side, Def.GetWidthCm(), Def.GetDepthCm());
		FindUncovered(CollectInSide(Facade, Frame, ESLPartKind::Panel, MaxGapCm), FVector2D(LengthCm, WallCm), MaxGapCm, FString::Printf(TEXT("Wand Seite %d"), Side), Problems);
		if (bGable && Side % 2 != 0)
		{
			FindGableGaps(Def, Facade, Side, Frame, MaxGapCm, Problems);
		}
	}

	// Dach im Grundriss, von vorn nach hinten gemessen.
	TArray<FArea> RoofAreas;
	for (const FSLPlacedPart& Placed : Facade.Parts)
	{
		const FSLPartInfo* const Info = FSLPartCatalog::Find(Placed.Part);
		if (Info != nullptr && Info->Kind == ESLPartKind::Roof)
		{
			const FVector First = Placed.Transform.GetLocation();
			const FVector Second = Placed.Transform.TransformPosition(FVector(Info->SizeCm.X, -Info->SizeCm.Y, 0.0));
			RoofAreas.Add({ FVector2D(FMath::Min(First.X, Second.X), FMath::Min(-First.Y, -Second.Y)), FVector2D(FMath::Max(First.X, Second.X), FMath::Max(-First.Y, -Second.Y)) });

			// Ein Satteldach steigt von beiden Traufen zur Mitte, ein Flachdach bleibt auf Höhe der Wände.
			const double InsideCm = FMath::Min(-First.Y, Def.GetDepthCm() + First.Y);
			const double ExpectedCm = Def.GetWallHeightCm() + (bGable ? InsideCm * FDims::RoofRiseCm / FDims::BayWidthCm : 0.0);
			if (FMath::Abs(First.Z - ExpectedCm) > MaxGapCm)
			{
				Problems.Add(FString::Printf(TEXT("Dach: %s bei %.0f cm liegt %.0f statt %.0f cm hoch"), *Placed.Part.ToString(), First.X, First.Z, ExpectedCm));
			}
		}
	}
	FindUncovered(RoofAreas, FVector2D(Def.GetWidthCm(), Def.GetDepthCm()), MaxGapCm, TEXT("Dach"), Problems);
	return Problems;
}

FString USLFacadeBuilder::DescribeFront(const USLBuildingDef& Def, const FSLFacade& Facade)
{
	FString Text = FString::Printf(TEXT("%d x %d, Farbe %.2f:"), Def.BayCount, Def.FloorCount, Def.ColorMix01);
	for (const FSLPlacedPart& Placed : Facade.Parts)
	{
		const FSLPartInfo* const Info = FSLPartCatalog::Find(Placed.Part);
		const bool bFront = Placed.Transform.GetLocation().Y == 0.0 && Placed.Transform.GetRotation().RotateVector(FVector::ForwardVector).X > 0.99;
		if (Info != nullptr && Info->Kind == ESLPartKind::Panel && bFront)
		{
			Text += TEXT(" ") + Placed.Part.ToString();
		}
	}
	return Text;
}
