// Tests für Modul 027 (Nachtlicht) ohne Grafikkarte. Start über Tools/Test.ps1 -Filter SL.Render.027
// GpuCost steht in SLNightLightGpuTests.cpp und braucht einen eigenen Lauf.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Interfaces/SLNightLights.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SLBlockTool.h"
#include "SLBuilding.h"
#include "SLBuildingAssets.h"
#include "SLBuildingDef.h"
#include "SLFacadeBuilder.h"
#include "SLLampComponent.h"
#include "SLLampPlan.h"
#include "SLLampShapes.h"
#include "SLLightDef.h"
#include "SLMaterialParams.h"
#include "SLMeasureLog.h"
#include "SLNightLight.h"
#include "SLNightLightAssets.h"
#include "SLNightLightSettings.h"
#include "SLNightLightSubsystem.h"
#include "SLPlantScatter.h"
#include "SLPlantSite.h"
#include "SLPlantTypes.h"
#include "SLPowerGrid.h"
#include "SLRoadAssets.h"
#include "SLRoadPath.h"
#include "SLRoadTestNet.h"
#include "SLRoadType.h"
#include "SLServices.h"
#include "SLStreetLamp.h"
#include "SLTestGame.h"
#include "SLVegetationAssets.h"
#include "SLVegetationSettings.h"
#include "SLVehicle.h"
#include "SLVehicleTestRig.h"
#include "SLWindowLightComponent.h"

namespace SLNightLightTests
{
	const TCHAR* const MeasureFolder = TEXT("027_Nachtlicht");
	constexpr double CmPerMeter = 100.0;
	constexpr double DayLx = 10000.0;
	constexpr double NightLx = 0.1;

	/** So oft rechnet ein Spiel mit 60 Bildern je Sekunde. */
	constexpr double FrameSec = 1.0 / 60.0;

	/** DA_NightLightSettings. nullptr mit Testfehler, wenn die Assets fehlen. */
	const USLNightLightSettings* LoadSettings(FAutomationTestBase& Test)
	{
		const USLNightLightSettings& Settings = USLNightLightSubsystem::LoadSettings();
		if (Settings.WindowHours.IsEmpty() || Settings.LowBeam == nullptr || Settings.FarMesh == nullptr)
		{
			Test.AddError(TEXT("DA_NightLightSettings fehlt oder ist leer. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
			return nullptr;
		}
		return &Settings;
	}

	/** Kleines Spiel mit laufendem Nachtlicht. */
	struct FNight
	{
		explicit FNight(FAutomationTestBase& Test)
			: Lights(Game.GetWorld()->GetSubsystem<USLNightLightSubsystem>())
			, Settings(LoadSettings(Test))
		{
			if (Test.TestNotNull(TEXT("USLNightLightSubsystem"), Lights) && Settings != nullptr)
			{
				// Die leere Testwelt startet kein Spiel, deshalb von Hand.
				Lights->OnWorldBeginPlay(*Game.GetWorld());
				bReady = true;
			}
		}

		ASLStreetLamp* AddLamp(const FTransform& Foot, bool bSodium = false)
		{
			UClass* const Class = FSLNightLightAssets::LoadLampClass(bSodium);
			ASLStreetLamp* const Lamp = Class != nullptr ? Game.GetWorld()->SpawnActor<ASLStreetLamp>(Class, Foot) : nullptr;
			if (Lamp != nullptr)
			{
				Lamp->DispatchBeginPlay();
				Lamps.Add(Lamp);
			}
			return Lamp;
		}

		int32 CountLit() const
		{
			int32 Count = 0;
			for (const ASLStreetLamp* const Lamp : Lamps)
			{
				Count += Lamp->GetLamp().GetLevel01() > 0.0 ? 1 : 0;
			}
			return Count;
		}

		FSLTestGame Game;
		USLNightLightSubsystem* Lights = nullptr;
		const USLNightLightSettings* Settings = nullptr;
		TArray<ASLStreetLamp*> Lamps;
		bool bReady = false;
	};

	/** Gerade Straße entlang +X. */
	FSLRoadPath MakeStraightRoad(double LengthM)
	{
		return FSLRoadPath::Make(FSLRoadPath::MakeKnots({ FVector::ZeroVector, FVector(LengthM * CmPerMeter, 0.0, 0.0) }), FSLRoadRules());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNightLightLampLuxTest, "SL.Render.027.LampLux",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNightLightLampLuxTest::RunTest(const FString& Parameters)
{
	using namespace SLNightLightTests;

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("LampLux"));
	constexpr int32 LampCount = 20;
	for (const TCHAR* const TypeName : { TEXT("Main"), TEXT("Side") })
	{
		FNight Night(*this);
		const USLRoadType* const Type = FSLRoadAssets::LoadType(TypeName);
		if (!Night.bReady || !TestNotNull(TEXT("Strassentyp"), Type))
		{
			return false;
		}
		const FSLRoadProfile Profile = Type->MakeProfile();
		const int32 SideCount = Profile.Kind == ESLRoadKind::Main ? 2 : 1;
		const double SpacingM = Night.Settings->LampSpacingM;
		// 2 m hinter jeder Einmündung beginnt die Reihe. Auf der Hauptstraße sind die Seiten um einen halben Abstand versetzt.
		const double LengthM = SpacingM * (LampCount / SideCount - (SideCount == 2 ? 0.5 : 1.0)) + 4.0;
		for (const FSLLampPlace& Place : FSLLampPlan::AlongRoad(MakeStraightRoad(LengthM), Profile, SpacingM * CmPerMeter, Night.Settings->LampEdgeCm))
		{
			Night.AddLamp(Place.Foot, Place.bSodium);
		}
		TestEqual(FString::Printf(TEXT("%s: Zahl der Laternen"), TypeName), Night.Lamps.Num(), LampCount);
		// Zeitsprung in die Nacht: Alles brennt sofort. Eine einzelne Lampe darf flackern, deshalb zählt der feste Teil ohne sie.
		Night.Lights->Update(NightLx, 22.0, FrameSec);
		for (ASLStreetLamp* const Lamp : Night.Lamps)
		{
			Lamp->GetLamp().SetLevel(1.0);
		}

		double MinLx = UE_BIG_NUMBER;
		double MaxLx = 0.0;
		double SumLx = 0.0;
		int32 PlaceCount = 0;
		// Nur die Fahrspuren, und nur dort, wo zu beiden Seiten noch genug Lampen stehen.
		for (double AlongM = 0.5 * LengthM - SpacingM; AlongM <= 0.5 * LengthM + SpacingM; AlongM += 0.5)
		{
			for (int32 Lane = 0; Lane < Profile.GetTotalLaneCount(); ++Lane)
			{
				for (const double Shift : { -0.4, 0.0, 0.4 })
				{
					const FVector Place(AlongM * CmPerMeter, Profile.GetLaneOffsetCm(Lane) + Shift * Profile.LaneWidthCm, 0.0);
					const double Lx = Night.Lights->GetLampLx(Place, FVector::UpVector);
					MinLx = FMath::Min(MinLx, Lx);
					MaxLx = FMath::Max(MaxLx, Lx);
					SumLx += Lx;
					++PlaceCount;
				}
			}
		}
		Log.AddRange(FString::Printf(TEXT("%s: dunkelste Stelle"), TypeName), MinLx, TEXT("lx"), 10.0, 30.0);
		Log.AddRange(FString::Printf(TEXT("%s: hellste Stelle"), TypeName), MaxLx, TEXT("lx"), 10.0, 30.0);
		Log.AddRange(FString::Printf(TEXT("%s: im Mittel"), TypeName), SumLx / PlaceCount, TEXT("lx"), 10.0, 30.0);
	}

	const USLLightDef* const Led = FSLNightLightAssets::LoadLight(TEXT("StreetLED"));
	if (!TestNotNull(TEXT("DA_Light_StreetLED"), Led))
	{
		return false;
	}
	Log.AddTarget(TEXT("Lichtstrom"), Led->FluxLm, TEXT("lm"), 8000.0, 0.0);
	Log.AddTarget(TEXT("Farbtemperatur"), Led->ColorKelvin, TEXT("K"), 3000.0, 0.0);
	Log.AddRange(TEXT("Reichweite"), Led->RangeM, TEXT("m"), 15.0, 25.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNightLightLampPlacesTest, "SL.Render.027.LampPlaces",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNightLightLampPlacesTest::RunTest(const FString& Parameters)
{
	using namespace SLNightLightTests;

	const USLNightLightSettings* const Settings = LoadSettings(*this);
	const FSLRoadTestNet Net = FSLRoadTestNet::MakeVeyara(*this);
	if (Settings == nullptr || !Net.IsValid())
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("LampPlaces"));
	TArray<FSLLampPlace> Places;
	for (int32 Road = 0; Road < Net.Roads.Num(); ++Road)
	{
		Places.Append(FSLLampPlan::AlongRoad(Net.Paths[Road], Net.Roads[Road].Profile, Settings->LampSpacingM * CmPerMeter, Settings->LampEdgeCm));
	}
	const int32 PlannedCount = Places.Num();
	FSLLampPlan::ClearLanes(Places, *Net.Graph, Settings->LampEdgeCm);
	Log.AddRange(TEXT("Laternen in L_Veyara"), Places.Num(), TEXT("Stueck"), 200.0, 20000.0);
	Log.AddRange(TEXT("Entfallen, weil sie auf einer Spur stuenden"), 100.0 * (PlannedCount - Places.Num()) / PlannedCount, TEXT("%"), 0.0, 5.0);
	double MinGapCm = UE_BIG_NUMBER;
	double LeastTowards = 1.0;
	for (const FSLLampPlace& Place : Places)
	{
		const FVector Foot = Place.Foot.GetLocation();
		const FSLLanePlace Nearest = Net.Graph->FindNearestLane(Foot);
		MinGapCm = FMath::Min(MinGapCm, FVector::Dist2D(Nearest.Position, Foot) - Net.Graph->GetData().Lanes[Nearest.Lane].WidthCm / 2.0);
		LeastTowards = FMath::Min(LeastTowards, Place.Foot.GetRotation().GetAxisX() | (Nearest.Position - Foot).GetSafeNormal2D());
	}
	Log.AddRange(TEXT("Kleinster Abstand zur Fahrspur"), MinGapCm, TEXT("cm"), 25.0, 500.0);
	Log.AddRange(TEXT("Ausleger zeigt zur Fahrbahn, schlechtester Cosinus"), LeastTowards, TEXT(""), 0.7, 1.0);

	// Auch auf der Kreuzung ist es hell, denn an jeder Einmündung steht eine Laterne.
	const USLLightDef* const Led = FSLNightLightAssets::LoadLight(TEXT("StreetLED"));
	if (!TestNotNull(TEXT("DA_Light_StreetLED"), Led))
	{
		return false;
	}
	double DarkestLx = UE_BIG_NUMBER;
	for (const FSLJunctionRecord& Junction : Net.Junctions)
	{
		if (Junction.Arms.Num() < 3)
		{
			continue;
		}
		double Lx = 0.0;
		for (const FSLLampPlace& Place : Places)
		{
			if (FVector::Dist2D(Place.Foot.GetLocation(), Junction.Position) < Led->RangeM * CmPerMeter)
			{
				Lx += Led->GetLx(ASLStreetLamp::GetLampPlace() * Place.Foot, Junction.Position, FVector::UpVector);
			}
		}
		DarkestLx = FMath::Min(DarkestLx, Lx);
	}
	Log.AddRange(TEXT("Dunkelste Kreuzung, in der Mitte"), DarkestLx, TEXT("lx"), 3.0, 60.0);

	// Laternen stehen mitten zwischen den Straßenbäumen, sonst leuchten sie nur die Krone an.
	const USLVegetationSettings* const Plants = FSLVegetationAssets::LoadSettings();
	if (!TestNotNull(TEXT("DA_VegetationSettings"), Plants))
	{
		return false;
	}
	TArray<FSLPlantCurb> Curbs;
	FSLPlantSite::AddCurbs(FTransform::Identity, Curbs);
	TArray<FSLLampPlace> Block = FSLLampPlan::AroundBlock(FTransform::Identity, Settings->LampSpacingM * CmPerMeter, Settings->LampEdgeCm);
	FSLLampPlan::MoveBetweenTrees(Block, Curbs, Plants->MakeRules());
	const FBox2D Everywhere(FVector2D(-100000.0, -100000.0), FVector2D(100000.0, 100000.0));
	const TArray<FSLPlantSpot> Trees = FSLPlantScatter(Plants->MakeSpecies(), Plants->MakeRules()).ScatterStreets(Everywhere, Curbs);
	double TreeGapCm = UE_BIG_NUMBER;
	double LampGapCm = UE_BIG_NUMBER;
	for (int32 Index = 0; Index < Block.Num(); ++Index)
	{
		const FVector Foot = Block[Index].Foot.GetLocation();
		for (const FSLPlantSpot& Tree : Trees)
		{
			TreeGapCm = FMath::Min(TreeGapCm, FVector::Dist2D(Tree.Location, Foot));
		}
		for (int32 Other = 0; Other < Index; ++Other)
		{
			LampGapCm = FMath::Min(LampGapCm, FVector::Dist2D(Block[Other].Foot.GetLocation(), Foot));
		}
	}
	TestTrue(TEXT("Baublock hat Baeume und Laternen"), !Trees.IsEmpty() && !Block.IsEmpty());
	Log.AddRange(TEXT("Naechster Baum an einer Laterne"), TreeGapCm / CmPerMeter, TEXT("m"), 5.0, 30.0);
	Log.AddRange(TEXT("Kleinster Abstand zweier Laternen am Block"), LampGapCm / CmPerMeter, TEXT("m"), 8.0, 40.0);

	// Jedes Licht der Stadt gehört zu genau einem Viertel mit höchstens 300 Lichtern.
	TArray<FVector2D> Flat;
	for (const FSLLampPlace& Place : Places)
	{
		Flat.Add(FVector2D(Place.Foot.GetLocation()));
	}
	const TArray<FSLPowerGroup> Groups = FSLPowerPlan::Split(Flat, Settings->MaxGroupLightCount, Settings->GroupPrefix);
	TArray<int32> Counts;
	Counts.SetNumZeroed(Groups.Num());
	int32 LostCount = 0;
	for (const FVector2D& Place : Flat)
	{
		const int32 Group = FSLPowerPlan::Find(Groups, FVector(Place, 0.0));
		LostCount += Group == INDEX_NONE ? 1 : 0;
		Counts[FMath::Max(Group, 0)] += Group == INDEX_NONE ? 0 : 1;
	}
	TestEqual(TEXT("Lichter ohne Viertel"), LostCount, 0);
	Log.AddRange(TEXT("Kleinstes Viertel"), FMath::Min(Counts), TEXT("Lichter"), 100.0, 300.0);
	Log.AddRange(TEXT("Groesstes Viertel"), FMath::Max(Counts), TEXT("Lichter"), 100.0, 300.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNightLightProfileTest, "SL.Render.027.Profiles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNightLightProfileTest::RunTest(const FString& Parameters)
{
	using namespace SLNightLightTests;

	if (LoadSettings(*this) == nullptr)
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Profiles"));
	for (const TCHAR* const Name : { TEXT("StreetLED"), TEXT("Sodium"), TEXT("Shop"), TEXT("Headlight"), TEXT("HeadlightHigh") })
	{
		const USLLightDef* const Def = FSLNightLightAssets::LoadLight(Name);
		if (!TestNotNull(Name, Def) || !TestTrue(FString::Printf(TEXT("%s: Profil vorhanden"), Name), Def->HasProfile() && Def->Profile.IsValid()))
		{
			return false;
		}
		// Die Dateien sind auf den Lichtstrom der Definition gerechnet.
		Log.AddTarget(FString::Printf(TEXT("%s: Lichtstrom der Datei"), Name), Def->ProfileFluxLm, TEXT("lm"), Def->FluxLm, 0.03);
		// Der Rand des Lichtkegels darf nichts Nennenswertes abschneiden.
		double ShownLm = 0.0;
		constexpr int32 RowCount = 360;
		constexpr int32 ColumnCount = 90;
		for (int32 Row = 0; Row < RowCount; ++Row)
		{
			const double LowRad = UE_DOUBLE_HALF_PI * FMath::Square(static_cast<double>(Row) / RowCount);
			const double HighRad = UE_DOUBLE_HALF_PI * FMath::Square((Row + 1.0) / RowCount);
			const double MiddleRad = (LowRad + HighRad) / 2.0;
			for (int32 Column = 0; Column < ColumnCount; ++Column)
			{
				const double TurnRad = UE_DOUBLE_TWO_PI * (Column + 0.5) / ColumnCount;
				const FVector Direction(FMath::Cos(MiddleRad), FMath::Sin(MiddleRad) * FMath::Cos(TurnRad), FMath::Sin(MiddleRad) * FMath::Sin(TurnRad));
				ShownLm += Def->GetCdTowards(Direction) * UE_DOUBLE_TWO_PI * (FMath::Cos(LowRad) - FMath::Cos(HighRad)) / ColumnCount;
			}
		}
		Log.AddRange(FString::Printf(TEXT("%s: Anteil im Kegel"), Name), 100.0 * ShownLm / Def->FluxLm, TEXT("%"), 95.0, 102.0);
	}
	for (const bool bSodium : { false, true })
	{
		TestEqual(TEXT("Laterne ist geschlossen"), FString::Join(FSLLampShapes::MakeStreetLamp(bSodium).FindProblems(), TEXT(", ")), FString());
		TestEqual(TEXT("Glas ist geschlossen"), FString::Join(FSLLampShapes::MakeStreetGlass(bSodium).FindProblems(), TEXT(", ")), FString());
	}
	TestEqual(TEXT("Ladenlampe ist geschlossen"), FString::Join(FSLLampShapes::MakeShopLamp().FindProblems(), TEXT(", ")), FString());
	TestEqual(TEXT("Leuchtrahmen ist geschlossen"), FString::Join(FSLLampShapes::MakeNeonFrame().FindProblems(), TEXT(", ")), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNightLightSwitchTimeTest, "SL.Render.027.SwitchTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNightLightSwitchTimeTest::RunTest(const FString& Parameters)
{
	using namespace SLNightLightTests;

	FNight Night(*this);
	if (!Night.bReady)
	{
		return false;
	}
	constexpr int32 LampCount = 200;
	for (int32 Index = 0; Index < LampCount; ++Index)
	{
		Night.AddLamp(FTransform(FVector(Index * 2800.0, 0.0, 0.0)));
	}
	if (!TestEqual(TEXT("Zahl der Laternen"), Night.Lamps.Num(), LampCount))
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("SwitchTime"));
	Night.Lights->Update(DayLx, 18.0, FrameSec);
	TestEqual(TEXT("Am Tag brennt keine"), Night.CountLit(), 0);

	// Die Dämmerung fällt langsam durch die Schwelle, die Uhr läuft weiter.
	double Hour = 18.0;
	double Lux = 60.0;
	double DarkSec = -1.0;
	double LastOnSec = -1.0;
	int32 HalfTimeCount = 0;
	for (double Seconds = 0.0; Seconds < 200.0; Seconds += FrameSec)
	{
		Lux = FMath::Max(Lux - FrameSec, NightLx);
		Hour += FrameSec / 120.0;
		Night.Lights->Update(Lux, Hour, FrameSec);
		if (DarkSec < 0.0 && Night.Lights->IsDark())
		{
			DarkSec = Seconds;
			Log.AddTarget(TEXT("Tageslicht beim Einschalten"), Lux, TEXT("lx"), 20.0);
		}
		if (DarkSec >= 0.0 && LastOnSec < 0.0)
		{
			const int32 LitCount = Night.CountLit();
			HalfTimeCount = Seconds - DarkSec <= 45.0 ? LitCount : HalfTimeCount;
			LastOnSec = LitCount == LampCount ? Seconds - DarkSec : -1.0;
		}
	}
	Log.AddRange(TEXT("Alle Laternen an nach"), LastOnSec, TEXT("s"), 60.0, 90.0);
	Log.AddRange(TEXT("Nach der halben Zeit brennen"), 100.0 * HalfTimeCount / LampCount, TEXT("%"), 40.0, 60.0);

	// Eine Wolke in der Dämmerung schaltet nicht hin und her.
	Night.Lights->Update(25.0, Hour, FrameSec);
	TestTrue(TEXT("Bei 25 lx bleiben sie an"), Night.Lights->IsDark());

	// Schlafen bis zum Mittag: alles sofort aus. Und zurück in die Nacht: alles sofort an.
	Night.Lights->Update(DayLx, 36.0, FrameSec);
	TestEqual(TEXT("Nach dem Sprung in den Tag"), Night.CountLit(), 0);
	Night.Lights->Update(NightLx, 47.0, FrameSec);
	TestEqual(TEXT("Nach dem Sprung in die Nacht"), Night.CountLit(), LampCount);

	// Natriumdampf braucht Minuten bis zur vollen Helligkeit.
	const USLLightDef* const Sodium = FSLNightLightAssets::LoadLight(TEXT("Sodium"));
	if (TestNotNull(TEXT("DA_Light_Sodium"), Sodium))
	{
		FSLLightWorld World;
		World.bDark = true;
		// Seed 2 flackert nicht.
		World.DarkSec = 5.0;
		Log.AddRange(TEXT("Natrium nach 5 s"), 100.0 * FSLLampSwitch::GetLamp(*Sodium, World, 2, 0.0).Level01, TEXT("%"), 1.0, 20.0);
		World.DarkSec = 300.0;
		Log.AddTarget(TEXT("Natrium nach 5 min"), 100.0 * FSLLampSwitch::GetLamp(*Sodium, World, 2, 0.0).Level01, TEXT("%"), 100.0, 0.001);
		World.DarkSec = FSLLightWorld::LongAgoSec;
		World.PowerSec = 30.0;
		Log.AddTarget(TEXT("Natrium 30 s nach einem Stromausfall"), 100.0 * FSLLampSwitch::GetLamp(*Sodium, World, 2, 0.0).Level01, TEXT("%"), 0.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNightLightWindowShareTest, "SL.Render.027.WindowShare",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNightLightWindowShareTest::RunTest(const FString& Parameters)
{
	using namespace SLNightLightTests;

	FNight Night(*this);
	const bool bExists = FPackageName::DoesPackageExist(FSLBuildingAssets::GetFolder() / TEXT("DA_Building_PH_01"));
	const TArray<const USLBuildingDef*> Defs = bExists ? USLBlockTool::LoadBuildings() : TArray<const USLBuildingDef*>();
	if (!Night.bReady || !TestFalse(TEXT("Gebaeude aus Modul 013"), Defs.IsEmpty()))
	{
		return false;
	}

	// Ein kleines Viertel: jedes Haus in zehn Ausführungen, gezählt wird wie im Shader.
	TArray<double> Rooms;
	constexpr int32 VariantCount = 10;
	for (const USLBuildingDef* const Def : Defs)
	{
		for (int32 Variant = 0; Variant < VariantCount; ++Variant)
		{
			for (const FSLPlacedPart& Part : USLFacadeBuilder::Build(*Def, Def->SeedNumber + 1000 * Variant).Parts)
			{
				if (Part.Part.ToString().StartsWith(TEXT("Window_")) && !Part.Part.ToString().Contains(TEXT("_Shop")))
				{
					Rooms.Add(Part.RoomSeed);
				}
			}
		}
	}
	const FTransform Origin;
	ASLBuilding* const House = Night.Game.GetWorld()->SpawnActorDeferred<ASLBuilding>(ASLBuilding::StaticClass(), Origin);
	const USLBuildingDef* const* const ShopDef = Defs.FindByPredicate([](const USLBuildingDef* Def) { return !Def->SignText.IsEmpty(); });
	if (!TestNotNull(TEXT("Haus"), House) || !TestNotNull(TEXT("Haus mit Laden"), ShopDef))
	{
		return false;
	}
	House->SetBuildingDef(*ShopDef);
	House->FinishSpawning(Origin);
	House->DispatchBeginPlay();
	const USLWindowLightComponent* const Windows = House->FindComponentByClass<USLWindowLightComponent>();
	if (!TestNotNull(TEXT("USLWindowLightComponent am Haus"), Windows))
	{
		return false;
	}

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("WindowShare"));
	Log.AddRange(TEXT("Gezaehlte Fenster"), Rooms.Num(), TEXT("Stueck"), 500.0, 1.0e6);
	for (const TPair<double, double>& Case : { TPair<double, double>(21.0, 35.0), TPair<double, double>(27.0, 8.0) })
	{
		for (int32 Day = 0; Day < 3; ++Day)
		{
			Night.Lights->Update(NightLx, 24.0 * Day + Case.Key, FrameSec);
			const double Share01 = Windows->GetShownShare01(/*bShop*/ false);
			const double Shift01 = Windows->GetRoomShift01();
			const int32 LitCount = Rooms.FilterByPredicate([Share01, Shift01](double Room) { return FSLLampSwitch::IsRoomLit(Room, Share01, Shift01); }).Num();
			const double SharePct = 100.0 * LitCount / Rooms.Num();
			Log.AddRange(FString::Printf(TEXT("Hell um %.0f Uhr, Nacht %d"), FMath::Fmod(Case.Key, 24.0), Day + 1), SharePct, TEXT("%"), Case.Value - 3.0, Case.Value + 3.0);
		}
	}

	// Kommen die Werte auch am Fenster an?
	const TArray<FSLHouseWindows> Parts = House->GetWindows();
	TestTrue(TEXT("Haus hat Fenster und Schaufenster"), Parts.ContainsByPredicate([](const FSLHouseWindows& Part) { return Part.bIsShop; })
		&& Parts.ContainsByPredicate([](const FSLHouseWindows& Part) { return !Part.bIsShop; }));
	for (const FSLHouseWindows& Part : Parts)
	{
		const TArray<float>& Data = Part.Component->GetCustomPrimitiveData().Data;
		if (TestTrue(TEXT("Fenster hat eigene Werte"), Data.Num() > SLGlowData::RoomShift01))
		{
			TestEqual(TEXT("Anteil am Fenster"), Data[SLGlowData::LitShare01], SLGlowData::OwnShareBase + static_cast<float>(Windows->GetShownShare01(Part.bIsShop)), 0.001f);
			TestEqual(TEXT("Reihenfolge am Fenster"), Data[SLGlowData::RoomShift01], static_cast<float>(Windows->GetRoomShift01()), 0.001f);
		}
	}
	TArray<USLLampComponent*> ShopLamps;
	House->GetComponents(ShopLamps);
	TestEqual(TEXT("Ladenlampe und Leuchtrahmen"), ShopLamps.Num(), 2);
	const USLLightDef* const Neon = Night.Settings->NeonLight;
	if (TestNotNull(TEXT("DA_Light_Neon"), Neon))
	{
		Log.AddRange(TEXT("Leuchtreklame"), Neon->GlowCdM2, TEXT("cd/m2"), 200.0, 800.0);
		int32 FlickerCount = 0;
		constexpr int32 SignCount = 4000;
		for (uint32 Seed = 0; Seed < SignCount; ++Seed)
		{
			FlickerCount += FSLLampSwitch::IsFlickering(*Neon, Seed) ? 1 : 0;
		}
		Log.AddRange(TEXT("Davon flackern"), 100.0 * FlickerCount / SignCount, TEXT("%"), 4.0, 6.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNightLightPowerCutTest, "SL.Render.027.PowerCut",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNightLightPowerCutTest::RunTest(const FString& Parameters)
{
	using namespace SLNightLightTests;

	FNight Night(*this);
	if (!Night.bReady)
	{
		return false;
	}
	constexpr int32 ColumnCount = 30;
	constexpr int32 RowCount = 24;
	TArray<FVector2D> Places;
	TArray<FSLFarLamp> FarLamps;
	for (int32 Index = 0; Index < ColumnCount * RowCount; ++Index)
	{
		const ASLStreetLamp* const Lamp = Night.AddLamp(FTransform(FVector(Index % ColumnCount * 2800.0, Index / ColumnCount * 5000.0, 0.0)));
		if (!TestNotNull(TEXT("Laterne"), Lamp))
		{
			return false;
		}
		Places.Add(FVector2D(Lamp->GetLamp().GetComponentLocation()));
		FarLamps.Add({ Lamp->GetLamp().GetComponentLocation(), FLinearColor::White });
	}
	ASLPowerGrid* const Grid = Night.Game.GetWorld()->SpawnActor<ASLPowerGrid>();
	if (!TestNotNull(TEXT("ASLPowerGrid"), Grid))
	{
		return false;
	}
	Grid->SetUp(FSLPowerPlan::Split(Places, Night.Settings->MaxGroupLightCount, Night.Settings->GroupPrefix), FarLamps, *Night.Settings);
	Grid->DispatchBeginPlay();

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("PowerCut"));
	const TArray<FName> Names = Night.Lights->GetGroupNames();
	Log.AddRange(TEXT("Viertel"), Names.Num(), TEXT("Stueck"), 3.0, 8.0);
	int32 LightCount = 0;
	for (const FName Name : Names)
	{
		LightCount += Night.Lights->GetLightCount(Name);
		Log.AddRange(Name.ToString(), Night.Lights->GetLightCount(Name), TEXT("Lichter"), 100.0, 300.0);
	}
	TestEqual(TEXT("Jede Laterne haengt an genau einem Viertel"), LightCount, ColumnCount * RowCount);
	const FName Target(TEXT("PortHalden_03"));
	if (!TestTrue(TEXT("Es gibt PortHalden_03"), Names.Contains(Target)))
	{
		return false;
	}

	Night.Lights->Update(NightLx, 22.0, FrameSec);
	TestEqual(TEXT("Vorher brennen alle"), Night.CountLit(), ColumnCount * RowCount);
	TestTrue(TEXT("Strom abgeschaltet"), Night.Lights->SetPower(Target, /*bOn*/ false));
	const auto CountInGroup = [&Night, Target](bool bInside)
	{
		int32 Count = 0;
		for (const ASLStreetLamp* const Lamp : Night.Lamps)
		{
			const bool bIsInside = Night.Lights->GetPowerGroup(Lamp->GetLamp().GetComponentLocation()) == Target;
			Count += bIsInside == bInside && Lamp->GetLamp().GetLevel01() > 0.0 ? 1 : 0;
		}
		return Count;
	};
	double Seconds = 0.0;
	while (Seconds < 2.0 && CountInGroup(/*bInside*/ true) > 0)
	{
		Seconds += FrameSec;
		Night.Lights->Update(NightLx, 22.0, FrameSec);
	}
	Log.AddRange(TEXT("Viertel dunkel nach"), Seconds, TEXT("s"), 0.0, 0.5);
	TestEqual(TEXT("Nachbarn bleiben hell"), CountInGroup(/*bInside*/ false), LightCount - Night.Lights->GetLightCount(Target));
	const int32 TargetIndex = Names.Find(Target);
	for (int32 Group = 0; Group < Names.Num(); ++Group)
	{
		const UPrimitiveComponent* const Far = Cast<UPrimitiveComponent>(Grid->GetFarLights(Group));
		TestTrue(TEXT("Lichter in der Ferne folgen dem Strom"), Far != nullptr && Far->GetVisibleFlag() == (Group != TargetIndex));
	}
	TestFalse(TEXT("Unbekanntes Viertel"), Night.Lights->SetPower(TEXT("PortHalden_99"), /*bOn*/ false));

	// Eine Laterne, die erst jetzt geladen wird, ist ebenfalls dunkel. Auch nach dem Laden eines Spielstands.
	const ASLStreetLamp* const Late = Night.AddLamp(FTransform(FVector((Grid->GetGroups()[TargetIndex].Min + Grid->GetGroups()[TargetIndex].Max) / 2.0, 0.0)));
	TestTrue(TEXT("Nachgeladene Laterne"), Late != nullptr && Late->GetLamp().GetLevel01() == (Night.Lights->HasPower(Late->GetLamp().GetComponentLocation()) ? 1.0 : 0.0));
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Night.Lights->WriteSave(Writer);
	Night.Lights->SetPower(Target, /*bOn*/ true);
	Night.Lights->Update(NightLx, 22.0, FrameSec);
	TestTrue(TEXT("Strom wieder da"), CountInGroup(/*bInside*/ true) > 0);
	FMemoryReader Reader(Bytes);
	Night.Lights->ReadSave(Reader, 1);
	Night.Lights->Update(NightLx, 22.0, FrameSec);
	TestEqual(TEXT("Nach dem Laden wieder dunkel"), CountInGroup(/*bInside*/ true), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNightLightHeadlightRangeTest, "SL.Render.027.HeadlightRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNightLightHeadlightRangeTest::RunTest(const FString& Parameters)
{
	using namespace SLNightLightTests;

	const USLNightLightSettings* const Settings = LoadSettings(*this);
	FSLVehicleTestRig Rig;
	Rig.AddRoad(300.0);
	ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this);
	USLNightLightSubsystem* const Lights = Rig.GetWorld().GetSubsystem<USLNightLightSubsystem>();
	if (Settings == nullptr || Vehicle == nullptr || !TestNotNull(TEXT("USLNightLightSubsystem"), Lights))
	{
		return false;
	}
	const FBox Body = Vehicle->CalculateComponentsBoundingBoxInLocalSpace(/*bNonColliding*/ false);
	const double NoseCm = Vehicle->GetActorTransform().TransformPosition(FVector(Body.Max.X, 0.0, 0.0)).X;
	// Hellste und dunkelste Stelle einer Wand auf der eigenen Spur, dort wo ein Mensch stünde: 3 m breit, vom Boden bis zum Knie.
	const auto MeasureWall = [&](double DistanceM)
	{
		TPair<double, double> Range(UE_BIG_NUMBER, 0.0);
		for (double Y = -150.0; Y <= 150.0; Y += 25.0)
		{
			for (double Z = 0.0; Z <= 50.0; Z += 10.0)
			{
				const double Lx = Lights->GetLampLx(FVector(NoseCm + DistanceM * CmPerMeter, Y, Z), -FVector::ForwardVector);
				Range.Key = FMath::Min(Range.Key, Lx);
				Range.Value = FMath::Max(Range.Value, Lx);
			}
		}
		return Range;
	};
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("HeadlightRange"));
	Log.AddTarget(TEXT("Ohne Licht"), MeasureWall(65.0).Value, TEXT("lx"), 0.0);
	Lights->SetHeadlights(*Vehicle, ESLHeadlights::Low);
	Log.AddRange(TEXT("Abblendlicht, hellste Stelle in 65 m"), MeasureWall(65.0).Value, TEXT("lx"), 3.0, 40.0);
	Log.AddTarget(TEXT("Abblendlicht je Seite"), Settings->LowBeam->FluxLm, TEXT("lm"), 1000.0, 0.0);
	// Gegenverkehr in 50 m, 3,5 m links, Augen auf 1,1 m: Mehr blendet.
	const FVector Eyes(NoseCm + 50.0 * CmPerMeter, -350.0, 110.0);
	Log.AddRange(TEXT("Abblendlicht im Auge des Gegenverkehrs"), Lights->GetLampLx(Eyes, -FVector::ForwardVector), TEXT("lx"), 0.0, 1.0);
	Lights->SetHeadlights(*Vehicle, ESLHeadlights::High);
	Log.AddRange(TEXT("Fernlicht, hellste Stelle in 200 m"), MeasureWall(200.0).Value, TEXT("lx"), 1.0, 40.0);
	Lights->SetHeadlights(*Vehicle, ESLHeadlights::Off);
	Log.AddTarget(TEXT("Wieder aus"), MeasureWall(65.0).Value, TEXT("lx"), 0.0);
	return true;
}

#endif
