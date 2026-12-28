#include "SLPlantSource.h"

#include "Misc/Crc.h"
#include "SLTextureMaker.h"
#include "SLTextureSetTable.h"

namespace
{
	/** So hoch reicht die Kollision eines Stamms. Höher kommt weder Auto noch Figur. */
	constexpr double TrunkHullTopCm = 500.0;
	constexpr double TrunkHullStepCm = 130.0;
}

FSLPlantSource::FSLPlantSource(const USLPlantShapeTable& Table, const FSLPlantShapeRow& InRow, int32 InVariant)
	: Row(InRow)
	, Bark(Table.FindBark(InRow))
	, Variant(InVariant)
	, Habit(InRow.GetHabit(InVariant))
	, Seed(static_cast<int32>(FCrc::StrCrc32(*InRow.GetVariantName(InVariant))))
	, Dice(Seed, InVariant, 1541)
	, HeightCm(InRow.HeightM * 100.0)
{
	const FSLPlantLookRow* const Look = Table.FindLook(InRow.Wood);
	BarkSizeCm = Look != nullptr ? Look->TextureSizeM * 100.0 : BarkSizeCm;
	// Das erste Exemplar hat genau die Höhe aus der Tabelle.
	HeightCm *= Variant == 0 ? 1.0 : 1.0 + Random(-1.0, 1.0) * InRow.HeightSpread01;
	Leaves = MakeLeaves();
	Flowers = MakeFlowers();
}

FVector FSLPlantSource::Spread(const FVector& Axis, double OpenDeg, double TurnDeg)
{
	FVector Side;
	FVector Up;
	Axis.FindBestAxisVectors(Side, Up);
	const double OpenRad = FMath::DegreesToRadians(OpenDeg);
	const double TurnRad = FMath::DegreesToRadians(TurnDeg);
	return Axis * FMath::Cos(OpenRad) + (Side * FMath::Cos(TurnRad) + Up * FMath::Sin(TurnRad)) * FMath::Sin(OpenRad);
}

FSLTubeLook FSLPlantSource::MakeBark(int32 Limb, uint8 Beat)
{
	FSLTubeLook Look = MakeStalk(Row.Wood, Limb, Beat);
	Look.TextureSizeCm = BarkSizeCm;
	Look.OffsetCm = Random(0.0, BarkSizeCm);
	if (Bark != nullptr)
	{
		Look.Relief = [Texture = Bark](double U, double V) { return FSLTextureMaker::GetReliefCm(*Texture, static_cast<float>(U), static_cast<float>(V)); };
	}
	return Look;
}

FSLTubeLook FSLPlantSource::MakeStalk(FName LookName, int32 Limb, uint8 Beat)
{
	FSLTubeLook Look;
	Look.Slot = Mesh.GetSlot(LookName);
	Look.Limb = Limb;
	Look.Beat = Beat;
	Look.TrunkShare = [this](const FVector& Place) { return GetTrunkShare(Place); };
	return Look;
}

void FSLPlantSource::AddStalk(const FSLTubeLook& Look, TConstArrayView<FVector> Places, double StartRadiusCm, double EndRadiusCm, double BranchShare01)
{
	TArray<FSLTubePoint> Points;
	for (int32 Index = 0; Index < Places.Num(); ++Index)
	{
		const double Along01 = static_cast<double>(Index) / FMath::Max(Places.Num() - 1, 1);
		Points.Add({ Places[Index], FMath::Lerp(StartRadiusCm, EndRadiusCm, Along01), BranchShare01 });
	}
	FSLPlantTube::Add(Mesh, Points, Look, /*bCapEnd*/ false);
}

FSLOrganSlots FSLPlantSource::GetSlots()
{
	const auto Pick = [this](FName Look) { return Mesh.GetSlot(Look.IsNone() ? Row.Leaf : Look); };
	FSLOrganSlots Slots;
	Slots.Slots[static_cast<int32>(ESLOrganPart::Leaf)] = Pick(Row.Leaf);
	// Nur Zapfen bestehen aus Holz. Ein Platz ohne Flächen wäre ein leerer Zeichenaufruf.
	Slots.Slots[static_cast<int32>(ESLOrganPart::Wood)] = Row.FlowerForm == ESLFlowerForm::Cone ? Pick(Row.Wood) : Slots.Slots[0];
	const bool bFlowers = Row.FlowerForm != ESLFlowerForm::None;
	const bool bPetals = bFlowers && Row.FlowerForm != ESLFlowerForm::Fruit && Row.FlowerForm != ESLFlowerForm::Cone;
	Slots.Slots[static_cast<int32>(ESLOrganPart::Flower)] = bPetals ? Pick(Row.Flower) : Slots.Slots[0];
	Slots.Slots[static_cast<int32>(ESLOrganPart::Core)] = Row.FlowerForm == ESLFlowerForm::Petals || Row.FlowerForm == ESLFlowerForm::Fruit ? Pick(Row.Core) : Slots.Slots[0];
	return Slots;
}

FSLOrganSlots FSLPlantSource::GetOneSlot(FName Look)
{
	FSLOrganSlots Slots;
	for (int32& Slot : Slots.Slots)
	{
		Slot = Mesh.GetSlot(Look);
	}
	return Slots;
}

int32 FSLPlantSource::AddLimb(const FVector& Base)
{
	// Seed01 0 gehört dem Stamm.
	return Mesh.Limbs.Add({ FVector3f(Base), static_cast<float>(Random(0.02, 1.0)) });
}

void FSLPlantSource::AddTrunkHulls(TConstArrayView<FSLTubePoint> Points)
{
	if (Points.Num() < 2)
	{
		return;
	}
	FVector Bottom = Points[0].Place - FVector(0.0, 0.0, PlantBuriedCm);
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		const FSLTubePoint& Point = Points[Index];
		const bool bEnd = Index + 1 == Points.Num() || Point.Place.Z > TrunkHullTopCm;
		if (Point.Place.Z - Bottom.Z > TrunkHullStepCm || bEnd)
		{
			Mesh.AddColumnHull(Bottom, Point.Place, Point.RadiusCm);
			Bottom = Point.Place;
		}
		if (bEnd)
		{
			break;
		}
	}
}

void FSLPlantSource::AddSkin(TConstArrayView<FVector> Places, TConstArrayView<FSLTubePoint> Middles, int32 CornerCount, const FVector2D& UvSpan, const FSLTubeLook& Look)
{
	const int32 RingCount = Middles.Num();
	const auto GetPlace = [&Places, CornerCount](int32 Ring, int32 Corner) -> const FVector&
	{
		return Places[Ring * CornerCount + (Corner + CornerCount) % CornerCount];
	};
	const FVector Axis = (Middles.Last().Place - Middles[0].Place).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	const int32 First = Mesh.Vertices.Num();
	for (int32 Ring = 0; Ring < RingCount; ++Ring)
	{
		const FSLTubePoint& Middle = Middles[Ring];
		// Die erste Ecke steht am Ende noch einmal, dort springt die Textur zurück.
		for (int32 Corner = 0; Corner <= CornerCount; ++Corner)
		{
			const FVector& Place = GetPlace(Ring, Corner);
			const FVector Across = GetPlace(Ring, Corner + 1) - GetPlace(Ring, Corner - 1);
			const FVector Along = GetPlace(FMath::Min(Ring + 1, RingCount - 1), Corner) - GetPlace(FMath::Max(Ring - 1, 0), Corner);
			const FVector Out = (Place - Middle.Place).GetSafeNormal(UE_SMALL_NUMBER, Ring == 0 ? -Axis : Axis);
			const FVector Normal = FVector::CrossProduct(Across, Along).GetSafeNormal(UE_SMALL_NUMBER, Out);
			FSLPlantVertex& Vertex = Mesh.Vertices.AddDefaulted_GetRef();
			Vertex.Place = FVector3f(Place);
			Vertex.Normal = FVector3f(FVector::DotProduct(Normal, Out) < 0.0 ? -Normal : Normal);
			Vertex.Uv = FVector2f(static_cast<float>(UvSpan.X * Corner / CornerCount), static_cast<float>(UvSpan.Y * Ring / (RingCount - 1)));
			Vertex.Motion = FColor(ToByte(Look.TrunkShare(Middle.Place)), ToByte(Middle.BranchShare01), 0, Look.Beat);
			Vertex.Limb = Look.Limb;
		}
	}
	const auto AddFace = [this, &Look](int32 A, int32 B, int32 C)
	{
		const FSLPlantVertex& From = Mesh.Vertices[A];
		const FVector3f Face = FVector3f::CrossProduct(Mesh.Vertices[B].Place - From.Place, Mesh.Vertices[C].Place - From.Place);
		// An der Spitze fallen Ecken zusammen.
		if (Face.SizeSquared() > UE_SMALL_NUMBER)
		{
			Mesh.AddTriangle(A, B, C, From.Normal + Mesh.Vertices[B].Normal + Mesh.Vertices[C].Normal, Look.Slot);
		}
	};
	for (int32 Ring = 0; Ring + 1 < RingCount; ++Ring)
	{
		for (int32 Corner = 0; Corner < CornerCount; ++Corner)
		{
			const int32 Low = First + Ring * (CornerCount + 1) + Corner;
			const int32 High = Low + CornerCount + 1;
			AddFace(Low, Low + 1, High + 1);
			AddFace(Low, High + 1, High);
		}
	}
}

TArray<FSLPlantOrgan> FSLPlantSource::MakeLeaves()
{
	constexpr int32 LeafKindCount = 7;
	TArray<FSLPlantOrgan> Organs;
	for (int32 Kind = 0; Kind < LeafKindCount; ++Kind)
	{
		switch (Row.LeafForm)
		{
		case ESLLeafForm::Lobed:
			Organs.Add(FSLPlantOrgans::MakeLobedLeaf(Dice));
			break;
		case ESLLeafForm::Needles:
			Organs.Add(FSLPlantOrgans::MakeNeedles(Dice, Row.KnotLeafCount * 7, Row.LeafWidthFactor, Row.LeafOpenDeg));
			break;
		case ESLLeafForm::Spray:
			Organs.Add(FSLPlantOrgans::MakeSpray(Dice, /*SideCount*/ 11, Row.LeafWidthFactor, /*Flatness01*/ 1.0 - Row.LeafMess01));
			break;
		case ESLLeafForm::Succulent:
			Organs.Add(FSLPlantOrgans::MakeSucculent(Row.LeafWidthFactor, Random(-20.0, 40.0)));
			break;
		case ESLLeafForm::Trefoil:
			Organs.Add(FSLPlantOrgans::MakeTrefoil(Dice));
			break;
		default:
		{
			FSLBladeForm Form;
			Form.Width = Row.LeafWidthFactor * Random(0.85, 1.15);
			Form.Belly01 = Random(0.38, 0.52);
			Form.FoldDeg = Random(6.0, 26.0);
			Form.CurlDeg = Random(5.0, 55.0);
			Form.Wave = Random(0.0, 0.07);
			Form.TipPower = 1.25;
			// Schmale Blätter brauchen weniger Stufen, um rund zu wirken.
			Form.StepCount = Row.LeafWidthFactor < 0.25f ? 2 : 3;
			if (Row.LeafForm == ESLLeafForm::Dagger)
			{
				Form.Belly01 = 0.2;
				Form.TipPower = 0.9;
				Form.FoldDeg = Random(20.0, 32.0);
				Form.CurlDeg = Random(-14.0, 14.0);
				Form.Stalk = 0.0;
				Form.Wave = 0.0;
			}
			Organs.Add(FSLPlantOrgans::MakeBlade(Form));
			break;
		}
		}
	}
	return Organs;
}

TArray<FSLPlantOrgan> FSLPlantSource::MakeFlowers()
{
	constexpr int32 FlowerKindCount = 4;
	TArray<FSLPlantOrgan> Organs;
	for (int32 Kind = 0; Kind < FlowerKindCount; ++Kind)
	{
		switch (Row.FlowerForm)
		{
		case ESLFlowerForm::Petals:
		{
			// Wenige Blütenblätter sind breit und überlappen, viele sind schmal wie bei Korbblütlern.
			const double PetalWidth = FMath::Clamp(5.2 / Row.PetalCount, 0.14, 1.1);
			Organs.Add(FSLPlantOrgans::MakeFlower(Dice, Row.PetalCount, PetalWidth, Random(12.0, 48.0), Row.PetalCount > 9 ? 0.34 : 0.2));
			break;
		}
		case ESLFlowerForm::Spike:
			Organs.Add(FSLPlantOrgans::MakeSpike(Dice, Row.PetalCount, /*RadiusShare*/ 0.1, /*OpenDeg*/ 60.0));
			break;
		case ESLFlowerForm::Panicle:
			Organs.Add(FSLPlantOrgans::MakeSpike(Dice, Row.PetalCount, /*RadiusShare*/ 0.2, /*OpenDeg*/ 38.0));
			break;
		case ESLFlowerForm::Plume:
			Organs.Add(FSLPlantOrgans::MakeSpike(Dice, Row.PetalCount, /*RadiusShare*/ 0.16, /*OpenDeg*/ 24.0));
			break;
		case ESLFlowerForm::Fruit:
			Organs.Add(FSLPlantOrgans::MakeFruit(Row.PetalCount >= 8 ? 0.5 : 0.36, /*SideCount*/ 6));
			break;
		case ESLFlowerForm::Cone:
			Organs.Add(FSLPlantOrgans::MakeCone(Dice));
			break;
		default:
			break;
		}
	}
	return Organs;
}
