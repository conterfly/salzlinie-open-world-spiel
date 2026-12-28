#include "SLPlantShapes.h"

#include "SLMeshShape.h"
#include "SLPlantSource.h"

const FName FSLPlantShapes::PitFrameSlot(TEXT("PitFrame"));
const FName FSLPlantShapes::PitSoilSlot(TEXT("PitSoil"));

FSLPlantMesh FSLPlantShapes::Build(const USLPlantShapeTable& Table, const FSLPlantShapeRow& Row, int32 Variant)
{
	FSLPlantSource Source(Table, Row, Variant);
	FSLPlantMesh Mesh;
	switch (Row.Form)
	{
	case ESLPlantForm::Palm:
		Mesh = Source.GrowPalm();
		break;
	case ESLPlantForm::Cactus:
		Mesh = Source.GrowCactus();
		break;
	case ESLPlantForm::Pads:
		Mesh = Source.GrowPads();
		break;
	case ESLPlantForm::Grass:
		Mesh = Source.GrowGrass();
		break;
	case ESLPlantForm::Rosette:
		Mesh = Source.GrowRosette();
		break;
	default:
		Mesh = Source.GrowWoody();
		break;
	}
	Mesh.DropEmptySlots();
	// Jeder Ast, jedes Blatt einer Agave und jede Kaktusscheibe bekommt eine eigene Nummer. 0 gehört dem Stamm.
	for (int32 Limb = 1; Limb < Mesh.Limbs.Num(); ++Limb)
	{
		Mesh.Limbs[Limb].Seed01 = static_cast<float>(Limb) / (Mesh.Limbs.Num() - 1);
	}
	return Mesh;
}

FSLMeshShape FSLPlantShapes::BuildPit(double SizeCm)
{
	constexpr double BeamCm = 6.0;
	constexpr double BeamTopCm = 3.0;
	constexpr double SoilTopCm = 1.0;
	constexpr double BottomCm = -4.0;
	const double HalfCm = SizeCm / 2.0;
	const double InnerCm = HalfCm - BeamCm;
	FSLMeshShape Shape;
	// Zwei lange und zwei kurze Balken, ohne gemeinsame Kanten
	for (const double Side : { -1.0, 1.0 })
	{
		const double Outer = Side * HalfCm;
		const double Inner = Side * InnerCm;
		Shape.AddBox(FBox(FVector(-HalfCm, FMath::Min(Outer, Inner), BottomCm), FVector(HalfCm, FMath::Max(Outer, Inner), BeamTopCm)), PitFrameSlot);
		Shape.AddBox(FBox(FVector(FMath::Min(Outer, Inner), -InnerCm + 0.1, BottomCm), FVector(FMath::Max(Outer, Inner), InnerCm - 0.1, BeamTopCm)), PitFrameSlot);
	}
	Shape.AddBox(FBox(FVector(-InnerCm + 0.1, -InnerCm + 0.1, BottomCm), FVector(InnerCm - 0.1, InnerCm - 0.1, SoilTopCm)), PitSoilSlot);
	return Shape;
}
