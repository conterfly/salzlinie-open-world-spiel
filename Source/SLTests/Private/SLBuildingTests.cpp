// Tests für Modul 013 (Gebäude). Start über Tools/Test.ps1 -Filter SL.World.013

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "SLBlockTool.h"
#include "SLBuildingAssets.h"
#include "SLBuildingDef.h"
#include "SLBuildingKit.h"
#include "SLFacadeBuilder.h"
#include "SLPartCatalog.h"
#include "SLStreetBlock.h"
#include "SLTestGame.h"
#include "StaticMeshCompiler.h"

namespace SLBuildingTests
{
	/** Größte erlaubte Lücke in einer Fassade (Modul 013). */
	constexpr double MaxGapCm = 1.0;

	const TCHAR* const MissingAssets = TEXT("Assets fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");

	TArray<const USLBuildingDef*> LoadBuildings(FAutomationTestBase& Test)
	{
		// Vorher nachsehen, sonst meldet jedes fehlende Asset zusätzlich einen Ladefehler.
		const bool bExists = FPackageName::DoesPackageExist(FSLBuildingAssets::GetFolder() / TEXT("DA_Building_PH_01"));
		const TArray<const USLBuildingDef*> Buildings = bExists ? USLBlockTool::LoadBuildings() : TArray<const USLBuildingDef*>();
		if (Buildings.IsEmpty())
		{
			Test.AddError(MissingAssets);
		}
		return Buildings;
	}

	const USLBuildingKit* LoadKit(FAutomationTestBase& Test)
	{
		const FString PackageName = FSLBuildingAssets::GetFolder() / TEXT("DA_BuildingKit");
		const USLBuildingKit* const Kit = FPackageName::DoesPackageExist(PackageName) ? LoadObject<USLBuildingKit>(nullptr, *(PackageName + TEXT(".DA_BuildingKit"))) : nullptr;
		if (Kit == nullptr)
		{
			Test.AddError(MissingAssets);
		}
		return Kit;
	}

	/** Kleines Spiel mit dem ganzen Straßenblock, Mitte im Ursprung. */
	struct FBlockWorld
	{
		explicit FBlockWorld(FAutomationTestBase& Test)
		{
			const TArray<const USLBuildingDef*> Buildings = LoadBuildings(Test);
			if (Buildings.IsEmpty() || LoadKit(Test) == nullptr)
			{
				return;
			}
			FString Problem;
			Street = USLBlockTool::Build(*Game.GetWorld(), FVector::ZeroVector, Buildings, Problem);
			if (Street == nullptr)
			{
				Test.AddError(Problem);
			}
		}

		/** Koordinaten einer Seite des Blocks: X an ihr entlang, Y nach außen. OutsideCm ist der Abstand zur Hausflucht. */
		static FTransform GetSide(int32 Side, double OutsideCm)
		{
			const double LengthCm = FSLStreetDims::BlockLengthCm + 2.0 * OutsideCm;
			const double WidthCm = FSLStreetDims::BlockWidthCm + 2.0 * OutsideCm;
			return FSLRectSides::GetFrame(Side, LengthCm, WidthCm) * FTransform(FVector(-LengthCm / 2.0, WidthCm / 2.0, 0.0));
		}

		FSLTestGame Game;
		ASLStreetBlock* Street = nullptr;
	};

	bool IsSamePart(const FSLPlacedPart& Left, const FSLPlacedPart& Right)
	{
		return Left.Part == Right.Part && Left.Transform.Equals(Right.Transform, 0.0) && Left.RoomSeed == Right.RoomSeed && Left.UvOffsetM == Right.UvOffsetM;
	}

	bool IsSameFacade(const FSLFacade& Left, const FSLFacade& Right)
	{
		bool bSame = Left.Parts.Num() == Right.Parts.Num() && Left.Sign.IsSet() == Right.Sign.IsSet();
		for (int32 Index = 0; bSame && Index < Left.Parts.Num(); ++Index)
		{
			bSame = IsSamePart(Left.Parts[Index], Right.Parts[Index]);
		}
		return bSame;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLFacadeDeterministicTest,
	"SL.World.013.FacadeDeterministic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFacadeDeterministicTest::RunTest(const FString& Parameters)
{
	using namespace SLBuildingTests;

	constexpr int32 RunCount = 10;
	TMap<FString, FName> BuildingsByFront;
	int32 ChangedBySeedCount = 0;
	const TArray<const USLBuildingDef*> Buildings = LoadBuildings(*this);
	for (const USLBuildingDef* const Building : Buildings)
	{
		const FSLFacade First = USLFacadeBuilder::Build(*Building, Building->SeedNumber);
		TestTrue(FString::Printf(TEXT("%s hat Bauteile"), *Building->Id.ToString()), First.Parts.Num() > 0);
		for (int32 Run = 1; Run < RunCount; ++Run)
		{
			TestTrue(FString::Printf(TEXT("%s, Lauf %d gleicht dem ersten"), *Building->Id.ToString(), Run + 1),
				IsSameFacade(First, USLFacadeBuilder::Build(*Building, Building->SeedNumber)));
		}
		ChangedBySeedCount += IsSameFacade(First, USLFacadeBuilder::Build(*Building, Building->SeedNumber + 1)) ? 0 : 1;

		// Der Block ist 90 m lang. Sind alle zwölf verschieden, wiederholt sich keine Fassade innerhalb von 60 m.
		const FString Front = USLFacadeBuilder::DescribeFront(*Building, First);
		if (const FName* const Twin = BuildingsByFront.Find(Front))
		{
			AddError(FString::Printf(TEXT("%s sieht von vorn aus wie %s"), *Building->Id.ToString(), *Twin->ToString()));
		}
		BuildingsByFront.Add(Front, Building->Id);
	}
	TestEqual(TEXT("Gebaeude, die ein anderer Zufallswert veraendert"), ChangedBySeedCount, Buildings.Num());
	AddInfo(FString::Printf(TEXT("%d Gebaeude, je %d Laeufe"), Buildings.Num(), RunCount));

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLFacadeNoGapsTest,
	"SL.World.013.FacadeNoGaps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFacadeNoGapsTest::RunTest(const FString& Parameters)
{
	using namespace SLBuildingTests;

	int32 GapCount = 0;
	int32 PartCount = 0;
	const TArray<const USLBuildingDef*> Buildings = LoadBuildings(*this);
	for (const USLBuildingDef* const Building : Buildings)
	{
		FSLFacade Facade = USLFacadeBuilder::Build(*Building, Building->SeedNumber);
		for (const FString& Gap : USLFacadeBuilder::FindGaps(*Building, Facade, MaxGapCm))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *Building->Id.ToString(), *Gap));
			++GapCount;
		}
		PartCount += Facade.Parts.Num();

		// Gegenprobe: Ein fehlendes Teil muss auffallen, sonst wäre die Prüfung wertlos.
		Facade.Parts.RemoveAt(0);
		TestTrue(FString::Printf(TEXT("%s: Pruefung findet ein fehlendes Teil"), *Building->Id.ToString()), !USLFacadeBuilder::FindGaps(*Building, Facade, MaxGapCm).IsEmpty());
	}
	AddInfo(FString::Printf(TEXT("%d Gebaeude, %d Teile, %d Luecken ueber %.0f cm"), Buildings.Num(), PartCount, GapCount, MaxGapCm));

	// Die Prüfung oben rechnet mit den Maßen aus dem Verzeichnis. Die Meshes müssen sie auch ausfüllen.
	if (const USLBuildingKit* const Kit = LoadKit(*this))
	{
		for (const FSLPartInfo& Part : FSLPartCatalog::GetAll())
		{
			const TObjectPtr<UStaticMesh>* const Mesh = Kit->Meshes.Find(Part.Name);
			const bool bCloses = Part.Kind == ESLPartKind::Panel || Part.Kind == ESLPartKind::Gable || Part.Kind == ESLPartKind::Roof;
			if (!bCloses || Mesh == nullptr || *Mesh == nullptr)
			{
				continue;
			}
			const FBox Box = (*Mesh)->GetBoundingBox();
			const bool bRoof = Part.Kind == ESLPartKind::Roof;
			const bool bFills = Box.Min.X <= MaxGapCm && Box.Max.X >= Part.SizeCm.X - MaxGapCm
				&& (bRoof ? Box.Min.Y <= MaxGapCm - Part.SizeCm.Y && Box.Max.Y >= -MaxGapCm : Box.Min.Z <= MaxGapCm && Box.Max.Z >= Part.SizeCm.Z - MaxGapCm);
			TestTrue(FString::Printf(TEXT("SM_%s fuellt seinen Platz"), *Part.Name.ToString()), bFills);
		}
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCurbHeightTest,
	"SL.World.013.CurbHeight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCurbHeightTest::RunTest(const FString& Parameters)
{
	using namespace SLBuildingTests;

	constexpr int32 PointsPerSide = 5;
	constexpr double MaxErrorCm = 0.5;
	const FBlockWorld Block(*this);
	if (Block.Street == nullptr)
	{
		return false;
	}

	const auto MeasureHeight = [&Block](const FVector& Point) -> TOptional<double>
	{
		FHitResult Hit;
		const FVector Reach(0.0, 0.0, 100.0);
		const bool bHit = Block.Game.GetWorld()->LineTraceSingleByChannel(Hit, Point + Reach, Point - Reach, ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(SLCurbTest), /*bTraceComplex*/ false));
		return bHit ? TOptional<double>(Hit.ImpactPoint.Z) : TOptional<double>();
	};

	double MinCm = TNumericLimits<double>::Max();
	double MaxCm = TNumericLimits<double>::Lowest();
	for (int32 Side = 0; Side < FSLRectSides::Count; ++Side)
	{
		// Kante zwischen Gehweg und Fahrbahn
		const FTransform Edge = FBlockWorld::GetSide(Side, FSLStreetDims::SidewalkWidthCm);
		const double LengthCm = FSLRectSides::GetLengthCm(Side, FSLStreetDims::BlockLengthCm, FSLStreetDims::BlockWidthCm);
		for (int32 Point = 0; Point < PointsPerSide; ++Point)
		{
			constexpr double FromEdgeCm = 8.0;
			const double AlongCm = FSLStreetDims::SidewalkWidthCm + (Point + 0.5) * LengthCm / PointsPerSide;
			const TOptional<double> CurbCm = MeasureHeight(Edge.TransformPosition(FVector(AlongCm, -FromEdgeCm, 0.0)));
			const TOptional<double> RoadCm = MeasureHeight(Edge.TransformPosition(FVector(AlongCm, FromEdgeCm, 0.0)));
			if (!CurbCm.IsSet() || !RoadCm.IsSet())
			{
				AddError(FString::Printf(TEXT("Seite %d, Stelle %d: Boden ohne Kollision"), Side, Point));
				continue;
			}
			const double HeightCm = CurbCm.GetValue() - RoadCm.GetValue();
			TestTrue(FString::Printf(TEXT("Seite %d, Stelle %d: Bordstein %.2f cm hoch"), Side, Point, HeightCm), FMath::Abs(HeightCm - FSLStreetDims::CurbHeightCm) <= MaxErrorCm);
			MinCm = FMath::Min(MinCm, HeightCm);
			MaxCm = FMath::Max(MaxCm, HeightCm);
		}
	}
	AddInfo(FString::Printf(TEXT("%d Stellen, Bordstein %.2f bis %.2f cm hoch"), PointsPerSide * FSLRectSides::Count, MinCm, MaxCm));

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCollisionWalkTest,
	"SL.World.013.CollisionWalk",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCollisionWalkTest::RunTest(const FString& Parameters)
{
	using namespace SLBuildingTests;

	constexpr int32 PlaceCount = 200;
	constexpr double StepCm = 10.0;
	constexpr double MinProgress = 0.9;
	// Maße einer stehenden Figur
	constexpr float RadiusCm = 35.0f;
	constexpr float HalfHeightCm = 90.0f;
	const FBlockWorld Block(*this);
	if (Block.Street == nullptr)
	{
		return false;
	}

	const UWorld& World = *Block.Game.GetWorld();
	const FCollisionShape Capsule = FCollisionShape::MakeCapsule(RadiusCm, HalfHeightCm);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLWalkTest), /*bTraceComplex*/ false);
	const double AroundCm = 2.0 * (FSLStreetDims::BlockLengthCm + FSLStreetDims::BlockWidthCm);
	const double WalkCm = AroundCm / PlaceCount;

	int32 StuckCount = 0;
	int32 TouchedCount = 0;
	for (int32 Place = 0; Place < PlaceCount; ++Place)
	{
		int32 Side = 0;
		double AlongCm = Place * WalkCm;
		while (AlongCm >= FSLRectSides::GetLengthCm(Side, FSLStreetDims::BlockLengthCm, FSLStreetDims::BlockWidthCm))
		{
			AlongCm -= FSLRectSides::GetLengthCm(Side, FSLStreetDims::BlockLengthCm, FSLStreetDims::BlockWidthCm);
			++Side;
		}

		// Schräg gegen die Wand laufen und an ihr entlanggleiten, zusammen einmal um den ganzen Block.
		const FTransform Wall = FBlockWorld::GetSide(Side, 0.0);
		const FVector Direction = Wall.TransformVector(FVector(1.0, -1.0, 0.0).GetSafeNormal());
		const FVector AlongWall = Wall.TransformVector(FVector::ForwardVector);
		const FVector Start = Wall.TransformPosition(FVector(AlongCm, RadiusCm + 1.0, FSLStreetDims::CurbHeightCm + HalfHeightCm + 2.0));
		FVector Position = Start;
		bool bTouched = false;
		const int32 StepCount = FMath::CeilToInt32(WalkCm / (StepCm * FVector::DotProduct(Direction, AlongWall)));
		for (int32 Step = 0; Step < StepCount; ++Step)
		{
			FVector Move = Direction * StepCm;
			for (int32 Slide = 0; Slide < 2; ++Slide)
			{
				FHitResult Hit;
				if (!World.SweepSingleByChannel(Hit, Position, Position + Move, FQuat::Identity, ECC_Pawn, Capsule, Params))
				{
					Position += Move;
					break;
				}
				bTouched = true;
				// Kurz vor dem Hindernis anhalten, den Rest des Schritts an ihm entlang.
				Position = Hit.Location + Hit.Normal * 0.1;
				Move = FVector::VectorPlaneProject(Move * (1.0 - Hit.Time), Hit.Normal);
			}
		}
		const double ProgressCm = FVector::DotProduct(Position - Start, AlongWall);
		const double ExpectedCm = StepCount * StepCm * FVector::DotProduct(Direction, AlongWall);
		TouchedCount += bTouched ? 1 : 0;
		if (ProgressCm < ExpectedCm * MinProgress)
		{
			++StuckCount;
			AddError(FString::Printf(TEXT("Haenger bei %s nach %.0f von %.0f cm"), *Position.ToCompactString(), ProgressCm, ExpectedCm));
		}
	}
	TestEqual(TEXT("Haenger"), StuckCount, 0);
	TestEqual(TEXT("Stellen mit Kontakt zur Wand"), TouchedCount, PlaceCount);
	AddInfo(FString::Printf(TEXT("%d Stellen, %d Haenger"), PlaceCount, StuckCount));

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNaniteCoverageTest,
	"SL.World.013.NaniteCoverage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNaniteCoverageTest::RunTest(const FString& Parameters)
{
	using namespace SLBuildingTests;

	constexpr int32 MinPartCount = 40;
	const USLBuildingKit* const Kit = LoadKit(*this);
	if (Kit == nullptr)
	{
		return false;
	}

	// Ohne Grafik baut die Engine keine Render-Daten. Dann zählt nur die Einstellung.
	const bool bCanCheckData = FApp::CanEverRender();
	int32 NaniteCount = 0;
	for (const FSLPartInfo& Part : FSLPartCatalog::GetAll())
	{
		const FString Name = Part.Name.ToString();
		const TObjectPtr<UStaticMesh>* const Found = Kit->Meshes.Find(Part.Name);
		UStaticMesh* const Mesh = Found != nullptr ? Found->Get() : nullptr;
		if (!TestNotNull(*FString::Printf(TEXT("Mesh fuer %s"), *Name), Mesh))
		{
			continue;
		}
		bool bNanite = Mesh->GetNaniteSettings().bEnabled;
		if (bCanCheckData)
		{
			FStaticMeshCompilingManager::Get().FinishCompilation({ Mesh });
			bNanite &= Mesh->HasValidNaniteData();
		}
		TestTrue(FString::Printf(TEXT("%s nutzt Nanite"), *Name), bNanite);
		NaniteCount += bNanite ? 1 : 0;

		for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
		{
			// Alles Durchsichtige oder Ausgeschnittene ist mit Nanite teuer oder unmöglich.
			const bool bOpaque = Slot.MaterialInterface != nullptr && Slot.MaterialInterface->GetBlendMode() == BLEND_Opaque;
			TestTrue(FString::Printf(TEXT("%s: %s ist deckend"), *Name, *Slot.MaterialSlotName.ToString()), bOpaque);
		}
	}
	const int32 PartCount = FSLPartCatalog::GetAll().Num();
	TestTrue(FString::Printf(TEXT("Mindestens %d Bauteile"), MinPartCount), PartCount >= MinPartCount);
	AddInfo(FString::Printf(TEXT("%d von %d Bauteilen nutzen Nanite%s"), NaniteCount, PartCount, bCanCheckData ? TEXT("") : TEXT(", Daten nur mit -Graphics geprueft")));

	return !HasAnyErrors();
}

#endif
