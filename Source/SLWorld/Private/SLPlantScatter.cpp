#include "SLPlantScatter.h"

#include "SLBuildingTypes.h"
#include "SLPlantClearings.h"
#include "SLPlantNoise.h"

namespace
{
	/** Quadratzentimeter je Hektar. */
	constexpr double HectareCm2 = 100000000.0;

	/** So weit wandert eine Pflanze in ihrer Zelle. Der Rest bleibt als Mindestabstand, sonst stünden Bäume ineinander. */
	constexpr double JitterShare01 = 0.7;

	/** Breite des Übergangs am Waldrand im Muster. */
	constexpr double ForestEdge01 = 0.05;

	/** Weniger Erde als das: Straßenrand oder Platz, da wächst nichts. */
	constexpr double MinSoil01 = 0.5;

	// Eigene Zufallsfolgen für jedes Muster, die Schichten beginnen bei LayerSalt.
	constexpr uint32 ForestSalt = 1501;
	constexpr uint32 MoistureSalt = 1511;
	constexpr uint32 StreetSalt = 1521;
	constexpr uint32 LayerSalt = 1531;

	/** Der obere Rand gehört zum Nachbarn, sonst stünde dort alles doppelt. */
	bool Owns(const FBox2D& Area, const FVector2D& Place)
	{
		return Place.X >= Area.Min.X && Place.X < Area.Max.X && Place.Y >= Area.Min.Y && Place.Y < Area.Max.Y;
	}
}

FSLPlantScatter::FSLPlantScatter(TArray<FSLPlantSpecies>&& InSpecies, const FSLPlantRules& InRules)
	: Species(MoveTemp(InSpecies))
	, Rules(InRules)
	, ForestLevel(FSLPlantNoise::FindLevel(InRules.ForestShare01, ForestSalt))
{
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		FLayer& Layer = Layers[Index];
		double ForestPerHa = 0.0;
		double MeadowPerHa = 0.0;
		for (int32 Kind = 0; Kind < Species.Num(); ++Kind)
		{
			if (static_cast<int32>(Species[Kind].Layer) == Index)
			{
				Layer.Species.Add(Kind);
				ForestPerHa += Species[Kind].ForestPerHa;
				MeadowPerHa += Species[Kind].MeadowPerHa;
			}
		}
		const double MaxPerHa = FMath::Max(ForestPerHa, MeadowPerHa);
		if (MaxPerHa > 0.0)
		{
			Layer.CellCm = FMath::Sqrt(HectareCm2 / MaxPerHa);
			Layer.ForestChance = ForestPerHa / MaxPerHa;
			Layer.MeadowChance = MeadowPerHa / MaxPerHa;
		}
	}
}

TArray<FSLPlantSpot> FSLPlantScatter::Scatter(const FBox2D& Area, ESLPlantLayer InLayer, const FSLPlantClearings& Clearings, FGroundSource Ground) const
{
	TArray<FSLPlantSpot> Spots;
	const FLayer& Layer = Layers[static_cast<int32>(InLayer)];
	if (Layer.CellCm <= 0.0 || !Area.bIsValid)
	{
		return Spots;
	}
	const bool bWoody = InLayer == ESLPlantLayer::Tree || InLayer == ESLPlantLayer::Bush;
	const double RoadGapCm = bWoody ? Rules.WoodyRoadGapCm : Rules.GroundRoadGapCm;
	const double BlockGapCm = bWoody ? Rules.WoodyBlockGapCm : Rules.GroundBlockGapCm;
	const FSLPlantClearings Near = Clearings.Cut(Area, FMath::Max(RoadGapCm, BlockGapCm));

	const int32 FirstX = FMath::FloorToInt32(Area.Min.X / Layer.CellCm);
	const int32 FirstY = FMath::FloorToInt32(Area.Min.Y / Layer.CellCm);
	const int32 LastX = FMath::FloorToInt32(Area.Max.X / Layer.CellCm);
	const int32 LastY = FMath::FloorToInt32(Area.Max.Y / Layer.CellCm);
	for (int32 Y = FirstY; Y <= LastY; ++Y)
	{
		for (int32 X = FirstX; X <= LastX; ++X)
		{
			// Alle Zahlen einer Zelle zuerst und in fester Reihenfolge, damit keine Prüfung die späteren verschiebt.
			FSLPlantDice Dice(X, Y, LayerSalt + static_cast<uint32>(InLayer));
			const double ShiftX = (Dice.Next() - 0.5) * JitterShare01;
			const double ShiftY = (Dice.Next() - 0.5) * JitterShare01;
			const double ForestChance = Dice.Next();
			const double Chance = Dice.Next();
			const double KindChance = Dice.Next();
			const double YawDeg = Dice.Next() * 360.0;
			const double Size01 = Dice.Next();

			const FVector2D Place((X + 0.5 + ShiftX) * Layer.CellCm, (Y + 0.5 + ShiftY) * Layer.CellCm);
			if (!Owns(Area, Place))
			{
				continue;
			}
			const bool bForest = ForestChance < GetForest01(Place);
			FSLPlantGround Spot;
			if (Chance >= (bForest ? Layer.ForestChance : Layer.MeadowChance) || !Ground(Place, Spot) || Spot.Soil01 < MinSoil01)
			{
				continue;
			}
			const int32 Kind = Choose(Layer, bForest, Spot, GetMoisture01(Place, Spot.Sand01), KindChance);
			const FVector Location(Place, Spot.HeightCm);
			if (Kind == INDEX_NONE || !Near.IsFree(Location, RoadGapCm, BlockGapCm))
			{
				continue;
			}
			FSLPlantSpot& Plant = Spots.AddDefaulted_GetRef();
			Plant.Location = Location;
			Plant.Species = Kind;
			Plant.Scale = FMath::Lerp(Species[Kind].MinScale, Species[Kind].MaxScale, Size01);
			// Holz wächst senkrecht, Gras folgt dem Hang.
			const FQuat Lean = bWoody ? FQuat::Identity : FQuat::FindBetweenNormals(FVector::UpVector, Spot.Normal);
			Plant.Rotation = Lean * FQuat(FVector::UpVector, FMath::DegreesToRadians(YawDeg));
		}
	}
	return Spots;
}

TArray<FSLPlantSpot> FSLPlantScatter::ScatterStreets(const FBox2D& Area, TConstArrayView<FSLPlantCurb> Curbs) const
{
	TArray<FSLPlantSpot> Spots;
	double ShareSum = 0.0;
	for (const FSLPlantSpecies& Kind : Species)
	{
		ShareSum += Kind.StreetShare;
	}
	if (ShareSum <= 0.0 || Rules.StreetSpacingCm <= 0.0)
	{
		return Spots;
	}
	for (const FSLPlantCurb& Curb : Curbs)
	{
		const double LengthCm = FVector::Dist2D(Curb.Start, Curb.End);
		const double UsableCm = LengthCm - 2.0 * Rules.StreetCornerGapCm;
		if (UsableCm < 0.0)
		{
			continue;
		}
		// Eine Straße, eine Art. Das wirkt gepflanzt und nicht gewachsen.
		const FVector Middle = (Curb.Start + Curb.End) / 2.0;
		FSLPlantDice StreetDice(FMath::RoundToInt32(Middle.X), FMath::RoundToInt32(Middle.Y), StreetSalt);
		double Choice = StreetDice.Next() * ShareSum;
		int32 Kind = INDEX_NONE;
		for (int32 Index = 0; Index < Species.Num() && Choice >= 0.0; ++Index)
		{
			Kind = Species[Index].StreetShare > 0.0 ? Index : Kind;
			Choice -= Species[Index].StreetShare;
		}

		const int32 GapCount = FMath::FloorToInt32(UsableCm / Rules.StreetSpacingCm);
		const double FirstCm = (LengthCm - GapCount * Rules.StreetSpacingCm) / 2.0;
		for (int32 Index = 0; Index <= GapCount; ++Index)
		{
			const double Along01 = (FirstCm + Index * Rules.StreetSpacingCm) / LengthCm;
			const FVector Location = FMath::Lerp(Curb.Start, Curb.End, Along01) + Curb.Inward * (FSLStreetDims::CurbWidthCm + Rules.PlantingStripCm / 2.0);
			const double YawDeg = StreetDice.Next() * 360.0;
			const double Size01 = StreetDice.Next();
			if (Owns(Area, FVector2D(Location)))
			{
				FSLPlantSpot& Plant = Spots.AddDefaulted_GetRef();
				Plant.Location = Location;
				Plant.Species = Kind;
				Plant.Scale = FMath::Lerp(Species[Kind].MinScale, Species[Kind].MaxScale, Size01);
				Plant.Rotation = FQuat(FVector::UpVector, FMath::DegreesToRadians(YawDeg));
			}
		}
	}
	return Spots;
}

double FSLPlantScatter::GetForest01(const FVector2D& Place) const
{
	if (Rules.ForestShare01 <= 0.0 || Rules.ForestShare01 >= 1.0)
	{
		return Rules.ForestShare01;
	}
	return FMath::Clamp((FSLPlantNoise::Get(Place, Rules.ForestPatchCm, ForestSalt) - ForestLevel) / ForestEdge01 + 0.5, 0.0, 1.0);
}

double FSLPlantScatter::GetMoisture01(const FVector2D& Place, double Sand01) const
{
	return FSLPlantNoise::Get(Place, Rules.MoisturePatchCm, MoistureSalt) * (1.0 - FMath::Clamp(Sand01, 0.0, 1.0));
}

int32 FSLPlantScatter::Choose(const FLayer& Layer, bool bForest, const FSLPlantGround& Ground, double Moisture01, double Chance) const
{
	const auto GetShare = [&](int32 Kind)
	{
		return Likes(Species[Kind], Ground, Moisture01) ? (bForest ? Species[Kind].ForestPerHa : Species[Kind].MeadowPerHa) : 0.0;
	};
	double Sum = 0.0;
	for (const int32 Kind : Layer.Species)
	{
		Sum += GetShare(Kind);
	}
	double Rest = Chance * Sum;
	for (const int32 Kind : Layer.Species)
	{
		const double Share = GetShare(Kind);
		if (Share > 0.0 && Rest < Share)
		{
			return Kind;
		}
		Rest -= Share;
	}
	return INDEX_NONE;
}

bool FSLPlantScatter::Likes(const FSLPlantSpecies& Kind, const FSLPlantGround& Ground, double Moisture01)
{
	const double SlopeDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Ground.Normal.Z, -1.0, 1.0)));
	return SlopeDeg <= Kind.MaxSlopeDeg && Ground.HeightCm >= Kind.MinHeightCm && Ground.HeightCm <= Kind.MaxHeightCm
		&& Moisture01 >= Kind.MinMoisture01 && Moisture01 <= Kind.MaxMoisture01;
}
