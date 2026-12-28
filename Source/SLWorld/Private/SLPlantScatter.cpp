#include "SLPlantScatter.h"

#include "SLBuildingTypes.h"
#include "SLPlantClearings.h"
#include "SLPlantNoise.h"

namespace
{
	/** Quadratzentimeter je Hektar. */
	constexpr double HectareCm2 = 100000000.0;

	/** So weit wandert eine dünne Pflanze in ihrer Zelle. Der Rest bleibt als Mindestabstand, sonst stünden Bäume ineinander. */
	constexpr double JitterShare01 = 0.7;

	/** So viel Platz braucht ein Stamm samt Wurzelanlauf neben sich, im Vergleich zu seiner Dicke. */
	constexpr double TrunkRoomFactor = 1.5;

	/** So viel häufiger ist eine Art in der Mitte ihres Flecks als im Mittel. */
	constexpr double MixFactor = 9.0;

	/** Lichte Stellen: So viel Gras und Kraut steht dort noch, wo es am dünnsten ist. */
	constexpr double ThinShare01 = 0.45;

	/** Anteil der Gegend an der Größe einer Pflanze, der Rest ist ihr eigener Zufall. */
	constexpr double SiteSizeShare01 = 0.55;

	/** Breite und Höhe weichen je Pflanze um diesen Anteil ab. */
	constexpr double ShapeSpread01 = 0.08;

	/** Kein Baum steht genau senkrecht. */
	constexpr double MaxLeanDeg = 3.0;

	/** So tief reichen die Meshes in den Boden, siehe PlantBuriedCm in SLEditor. Etwas Rest bleibt für Unebenheiten. */
	constexpr double BuriedCm = 30.0;

	/** Breite des Übergangs am Waldrand im Muster. */
	constexpr double ForestEdge01 = 0.05;

	/** Weniger Erde als das: Straßenrand oder Platz, da wächst nichts. */
	constexpr double MinSoil01 = 0.5;

	// Eigene Zufallsfolgen für jedes Muster, die Schichten beginnen bei LayerSalt.
	constexpr uint32 ForestSalt = 1501;
	constexpr uint32 MoistureSalt = 1511;
	constexpr uint32 StreetSalt = 1521;
	constexpr uint32 LayerSalt = 1531;
	constexpr uint32 ThinSalt = 1541;
	constexpr uint32 SizeSalt = 1551;
	constexpr uint32 MixSalt = 1561;

	/** Der obere Rand gehört zum Nachbarn, sonst stünde dort alles doppelt. */
	bool Owns(const FBox2D& Area, const FVector2D& Place)
	{
		return Place.X >= Area.Min.X && Place.X < Area.Max.X && Place.Y >= Area.Min.Y && Place.Y < Area.Max.Y;
	}

	/** Größe einer Pflanze: Breite und Höhe gehen etwas auseinander. */
	FVector MakeScale(const FSLPlantSpecies& Kind, double Size01, FSLPlantDice& Dice)
	{
		const double Size = FMath::Lerp(Kind.MinScale, Kind.MaxScale, Size01);
		const double Wide = Size * (1.0 + (Dice.Next() * 2.0 - 1.0) * ShapeSpread01);
		const double High = Size * (1.0 + (Dice.Next() * 2.0 - 1.0) * ShapeSpread01);
		return FVector(Wide, Wide, High);
	}

	FQuat MakeTurn(double Turn01)
	{
		return FQuat(FVector::UpVector, UE_DOUBLE_TWO_PI * Turn01);
	}

	/** Neigt sich um höchstens MaxLeanDeg in eine zufällige Richtung. */
	FQuat MakeLean(FSLPlantDice& Dice)
	{
		const double AngleRad = UE_DOUBLE_TWO_PI * Dice.Next();
		const double LeanDeg = MaxLeanDeg * FMath::Square(Dice.Next());
		return FQuat(FVector(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0), FMath::DegreesToRadians(LeanDeg));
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
		// Erst Stück je Hektar, am Ende Anteil der Zellen
		for (int32 Kind = 0; Kind < Species.Num(); ++Kind)
		{
			const FSLPlantSpecies& Values = Species[Kind];
			if (static_cast<int32>(Values.Layer) != Index)
			{
				continue;
			}
			Layer.Species.Add(Kind);
			Layer.ThickestTrunkCm = FMath::Max(Layer.ThickestTrunkCm, Values.TrunkCm);
			for (int32 Climate = 0; Climate < Layer.Climates.Num(); ++Climate)
			{
				const bool bLives = Values.LivesIn(static_cast<ESLPlantClimate>(Climate));
				Layer.Climates[Climate].Forest += bLives ? Values.ForestPerHa : 0.0;
				Layer.Climates[Climate].Meadow += bLives ? Values.MeadowPerHa : 0.0;
			}
		}
		double MaxPerHa = 0.0;
		for (FChance& Climate : Layer.Climates)
		{
			if (Index == static_cast<int32>(ESLPlantLayer::Tree))
			{
				Climate.Forest = FMath::Min(Climate.Forest, Rules.MaxTreesPerHa);
				Climate.Meadow = FMath::Min(Climate.Meadow, Rules.MaxTreesPerHa);
			}
			MaxPerHa = FMath::Max3(MaxPerHa, Climate.Forest, Climate.Meadow);
		}
		if (MaxPerHa <= 0.0)
		{
			continue;
		}
		Layer.CellCm = FMath::Sqrt(HectareCm2 / MaxPerHa);
		for (FChance& Climate : Layer.Climates)
		{
			Climate.Forest /= MaxPerHa;
			Climate.Meadow /= MaxPerHa;
			Layer.Most.Forest = FMath::Max(Layer.Most.Forest, Climate.Forest);
			Layer.Most.Meadow = FMath::Max(Layer.Most.Meadow, Climate.Meadow);
		}
	}
}

double FSLPlantScatter::GetReachCm(ESLPlantLayer InLayer) const
{
	const FLayer& Layer = Layers[static_cast<int32>(InLayer)];
	return Layer.ThickestTrunkCm > 0.0 ? Layer.CellCm : 0.0;
}

double FSLPlantScatter::GetJitter01(double CellCm, double TrunkCm)
{
	return JitterShare01 * FMath::Clamp(1.0 - TrunkRoomFactor * TrunkCm / CellCm, 0.0, 1.0);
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
			// Alle Zahlen einer Zelle in fester Reihenfolge, damit keine Prüfung die späteren verschiebt.
			FSLPlantDice Dice(X, Y, LayerSalt + static_cast<uint32>(InLayer));
			const double ShiftX = Dice.Next() - 0.5;
			const double ShiftY = Dice.Next() - 0.5;
			const double ForestChance = Dice.Next();
			const double Chance = Dice.Next();
			const double KindChance = Dice.Next();
			const double Turn01 = Dice.Next();
			const double OwnSize01 = Dice.Next();
			const double VariantChance = Dice.Next();
			const auto GetPlace = [&](double TrunkCm)
			{
				const double Jitter01 = GetJitter01(Layer.CellCm, TrunkCm);
				return FVector2D((X + 0.5 + ShiftX * Jitter01) * Layer.CellCm, (Y + 0.5 + ShiftY * Jitter01) * Layer.CellCm);
			};

			// Am Wunschplatz fällt die Wahl der Art. Ein dicker Baum rückt danach zur Mitte und kann so noch in die Fläche kommen.
			FVector2D Place = GetPlace(0.0);
			if (Layer.ThickestTrunkCm <= 0.0 && !Owns(Area, Place))
			{
				continue;
			}
			const bool bForest = ForestChance < GetForest01(Place);
			FSLPlantGround Spot;
			Spot.Climate = Rules.Climate;
			if (Chance >= (bForest ? Layer.Most.Forest : Layer.Most.Meadow) || !Ground(Place, Spot) || Spot.Soil01 < MinSoil01)
			{
				continue;
			}
			const FChance& Limit = Layer.Climates[static_cast<int32>(Spot.Climate)];
			const double Thin01 = bWoody ? 1.0 : FMath::Lerp(ThinShare01, 1.0, GetSpread01(Place, Rules.MixPatchCm, ThinSalt));
			if (Chance >= (bForest ? Limit.Forest : Limit.Meadow) * Thin01)
			{
				continue;
			}
			const int32 Kind = Choose(Layer, bForest, Place, Spot, KindChance);
			if (Kind == INDEX_NONE)
			{
				continue;
			}
			const FSLPlantSpecies& Values = Species[Kind];
			if (Values.TrunkCm > 0.0)
			{
				Place = GetPlace(Values.TrunkCm);
				if (!Ground(Place, Spot) || Spot.Soil01 < MinSoil01)
				{
					continue;
				}
			}
			const FVector Location(Place, Spot.HeightCm);
			if (!Owns(Area, Place) || !Near.IsFree(Location, RoadGapCm, BlockGapCm))
			{
				continue;
			}
			const double Size01 = FMath::Lerp(OwnSize01, GetSpread01(Place, Rules.MixPatchCm * 2.0, SizeSalt), SiteSizeShare01);
			FSLPlantSpot& Plant = Spots.AddDefaulted_GetRef();
			Plant.Species = Kind;
			Plant.Variant = Values.ChooseVariant(bForest ? ESLPlantHabit::Forest : ESLPlantHabit::Open, VariantChance);
			Plant.Scale = MakeScale(Values, Size01, Dice);
			// Holz wächst fast senkrecht, Gras folgt dem Hang.
			Plant.Rotation = (bWoody ? MakeLean(Dice) : FQuat::FindBetweenNormals(FVector::UpVector, Spot.Normal)) * MakeTurn(Turn01);
			// Am Hang schaut talseits sonst der Stammfuß aus dem Boden.
			const double Slope = Spot.Normal.Z > UE_KINDA_SMALL_NUMBER ? FVector2D(Spot.Normal).Size() / Spot.Normal.Z : 0.0;
			const double FootCm = Values.TrunkCm * TrunkRoomFactor / 2.0 * Plant.Scale.X * Slope;
			Plant.Location = Location - FVector(0.0, 0.0, FMath::Max(FootCm - BuriedCm * Plant.Scale.Z, 0.0));
		}
	}
	return Spots;
}

TArray<FSLPlantSpot> FSLPlantScatter::ScatterStreets(const FBox2D& Area, TConstArrayView<FSLPlantCurb> Curbs) const
{
	TArray<FSLPlantSpot> Spots;
	const auto GetShare = [this](int32 Kind) { return Species[Kind].LivesIn(Rules.Climate) ? Species[Kind].StreetShare : 0.0; };
	double ShareSum = 0.0;
	for (int32 Index = 0; Index < Species.Num(); ++Index)
	{
		ShareSum += GetShare(Index);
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
			Kind = GetShare(Index) > 0.0 ? Index : Kind;
			Choice -= GetShare(Index);
		}

		const int32 GapCount = FMath::FloorToInt32(UsableCm / Rules.StreetSpacingCm);
		const double FirstCm = (LengthCm - GapCount * Rules.StreetSpacingCm) / 2.0;
		for (int32 Index = 0; Index <= GapCount; ++Index)
		{
			const double Along01 = (FirstCm + Index * Rules.StreetSpacingCm) / LengthCm;
			const FVector Location = FMath::Lerp(Curb.Start, Curb.End, Along01) + Curb.Inward * (FSLStreetDims::CurbWidthCm + Rules.PlantingStripCm / 2.0);
			// Erst alles würfeln, damit jeder Baum gleich aussieht, egal welches Kartenstück ihn setzt.
			FSLPlantSpot Plant;
			Plant.Location = Location;
			Plant.Species = Kind;
			Plant.Variant = Species[Kind].ChooseVariant(ESLPlantHabit::Street, StreetDice.Next());
			Plant.Rotation = MakeTurn(StreetDice.Next());
			const double Size01 = StreetDice.Next();
			Plant.Scale = MakeScale(Species[Kind], Size01, StreetDice);
			if (Owns(Area, FVector2D(Location)))
			{
				Spots.Add(Plant);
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

int32 FSLPlantScatter::Choose(const FLayer& Layer, bool bForest, const FVector2D& Place, const FSLPlantGround& Ground, double Chance) const
{
	const double Moisture01 = GetMoisture01(Place, Ground.Sand01);
	TArray<double, TInlineAllocator<32>> Shares;
	double Sum = 0.0;
	for (const int32 Kind : Layer.Species)
	{
		const FSLPlantSpecies& Values = Species[Kind];
		double Share = bForest ? Values.ForestPerHa : Values.MeadowPerHa;
		if (Share > 0.0 && Values.LivesIn(Ground.Climate) && Likes(Values, Ground, Moisture01))
		{
			Share *= FMath::Pow(MixFactor, 2.0 * GetSpread01(Place, Rules.MixPatchCm, MixSalt + 2 * static_cast<uint32>(Kind)) - 1.0);
		}
		else
		{
			Share = 0.0;
		}
		Shares.Add(Share);
		Sum += Share;
	}
	double Rest = Chance * Sum;
	for (int32 Index = 0; Index < Shares.Num(); ++Index)
	{
		if (Shares[Index] > 0.0 && Rest < Shares[Index])
		{
			return Layer.Species[Index];
		}
		Rest -= Shares[Index];
	}
	return INDEX_NONE;
}

double FSLPlantScatter::GetSpread01(const FVector2D& Place, double PatchCm, uint32 Salt)
{
	// Das Muster häuft sich um 0,5. Gestreckt kommen auch die Enden oft genug vor.
	constexpr double Stretch = 2.2;
	return FMath::SmoothStep(0.0, 1.0, (FSLPlantNoise::Get(Place, PatchCm, Salt) - 0.5) * Stretch + 0.5);
}

bool FSLPlantScatter::Likes(const FSLPlantSpecies& Kind, const FSLPlantGround& Ground, double Moisture01)
{
	const double SlopeDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Ground.Normal.Z, -1.0, 1.0)));
	return SlopeDeg <= Kind.MaxSlopeDeg && Ground.HeightCm >= Kind.MinHeightCm && Ground.HeightCm <= Kind.MaxHeightCm
		&& Moisture01 >= Kind.MinMoisture01 && Moisture01 <= Kind.MaxMoisture01;
}
