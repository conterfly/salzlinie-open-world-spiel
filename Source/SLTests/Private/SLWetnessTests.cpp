// Tests für Modul 026 (Nasse Oberflächen) ohne Grafikkarte. Start über Tools/Test.ps1 -Filter SL.Render.026
// GpuCost steht in SLWetnessGpuTests.cpp und braucht einen eigenen Lauf.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/World.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "Misc/AutomationTest.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SLMeasureLog.h"
#include "SLPuddleFinder.h"
#include "SLPuddleMask.h"
#include "SLServices.h"
#include "SLSunExposure.h"
#include "SLSurfaceTypes.h"
#include "SLVehicle.h"
#include "SLVehicleTestRig.h"
#include "SLWaterAccounts.h"
#include "SLWetnessSettings.h"
#include "SLWetnessSubsystem.h"

namespace SLWetnessTests
{
	const TCHAR* const MeasureFolder = TEXT("026_Nasse-Oberflaechen");
	constexpr double SecPerMin = 60.0;
	const FSLSunExposure Shade = { 0.0, 0.0, 0.0 };

	/** Die Werte aus DA_WetnessSettings. nullptr mit Testfehler, wenn das Asset fehlt. */
	const USLWetnessSettings* LoadSettings(FAutomationTestBase& Test)
	{
		const USLWetnessSettings& Settings = USLWetnessSubsystem::LoadSettings();
		if (Settings.WetFrictions.IsEmpty() || Settings.Soils.IsEmpty())
		{
			Test.AddError(TEXT("DA_WetnessSettings fehlt oder ist leer. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
			return nullptr;
		}
		return &Settings;
	}

	/** Mittags bei klarem Himmel und 30 Grad. */
	FSLDryingAir MakeSunnyAir(const USLWetnessSettings& Settings)
	{
		FSLDryingAir Air;
		Air.GroundLux = Settings.SunLx;
		Air.TemperatureC = 30.0;
		return Air;
	}

	FVector GetNoonSun()
	{
		return FSLSunExposure::GetSunDirection(1);
	}

	/** Zeit, bis die Nässe an dieser Stelle 1 (bRising) oder 0 erreicht. */
	double MeasureSec(FSLWaterAccounts& Water, double RainMmH, const FSLDryingAir& Air, bool bRising, const FSLSunExposure& Exposure)
	{
		constexpr double StepSec = 0.25;
		constexpr double LimitSec = 7200.0;
		double Seconds = 0.0;
		while (Seconds < LimitSec && (bRising ? Water.GetWet01(Exposure) < 1.0 : Water.GetWet01(Exposure) > 0.0))
		{
			Water.Advance(StepSec, RainMmH, Air, GetNoonSun());
			Seconds += StepSec;
		}
		return Seconds;
	}

	FGameplayTag GetSurfaceTag(const TCHAR* Name)
	{
		const FSLSurfaceType* const Type = FSLSurfaceTypes::GetAll().FindByPredicate([Name](const FSLSurfaceType& Item) { return FCString::Strcmp(Item.Name, Name) == 0; });
		return Type != nullptr ? Type->Tag : FGameplayTag();
	}

	uint8 GetSurfaceIndex(const TCHAR* Name)
	{
		return static_cast<uint8>(FSLSurfaceTypes::GetAll().IndexOfByPredicate([Name](const FSLSurfaceType& Item) { return FCString::Strcmp(Item.Name, Name) == 0; }));
	}

	/** Asphalt in Höhe 0 mit laufender Wasserbilanz. Die Karten liegen um den Nullpunkt. */
	struct FWetRoad
	{
		explicit FWetRoad(FAutomationTestBase& Test)
		{
			Rig.AddRoad(400.0);
			Wetness = Rig.GetWorld().GetSubsystem<USLWetnessSubsystem>();
			if (Test.TestNotNull(TEXT("USLWetnessSubsystem"), Wetness) && LoadSettings(Test) != nullptr)
			{
				// Die leere Testwelt startet kein Spiel, deshalb von Hand.
				Wetness->OnWorldBeginPlay(Rig.GetWorld());
				Wetness->Update(FVector::ZeroVector, 0.0);
				bReady = true;
			}
		}

		FSLSurfaceState Query(const FVector& Location) const { return USLServices::Find<ISLSurfaceQuery>(&Rig.GetWorld())->QuerySurface(Location); }

		FSLVehicleTestRig Rig;
		USLWetnessSubsystem* Wetness = nullptr;
		bool bReady = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessWetTimeTest, "SL.Render.026.WetTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWetnessWetTimeTest::RunTest(const FString& Parameters)
{
	using namespace SLWetnessTests;

	const USLWetnessSettings* const Settings = LoadSettings(*this);
	if (Settings == nullptr)
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("WetTime"));
	FSLWaterAccounts Light(*Settings);
	Log.AddTarget(TEXT("Ganz nass bei 6 mm/h"), MeasureSec(Light, 6.0, FSLDryingAir(), /*bRising*/ true, FSLSunExposure()), TEXT("s"), 90.0);
	FSLWaterAccounts Heavy(*Settings);
	Log.AddTarget(TEXT("Ganz nass bei 25 mm/h"), MeasureSec(Heavy, 25.0, FSLDryingAir(), /*bRising*/ true, FSLSunExposure()), TEXT("s"), 30.0);

	FSLWaterAccounts Puddles(*Settings);
	double FillSec = 0.0;
	while (Puddles.GetFill01() < 1.0 && FillSec < 1000.0)
	{
		Puddles.Advance(1.0, 6.0, FSLDryingAir(), GetNoonSun());
		FillSec += 1.0;
	}
	Log.AddTarget(TEXT("Pfuetzen voll bei 6 mm/h"), FillSec, TEXT("s"), 240.0);
	Log.AddTarget(TEXT("Tiefste Pfuetze"), Puddles.GetDepthCm(10.0), TEXT("cm"), 3.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessDryTimeTest, "SL.Render.026.DryTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWetnessDryTimeTest::RunTest(const FString& Parameters)
{
	using namespace SLWetnessTests;

	const USLWetnessSettings* const Settings = LoadSettings(*this);
	if (Settings == nullptr)
	{
		return false;
	}
	const FSLDryingAir Sunny = MakeSunnyAir(*Settings);
	FSLDryingAir Overcast = Sunny;
	Overcast.GroundLux = Settings->OvercastLx;
	FSLDryingAir Night = Sunny;
	Night.GroundLux = 0.0;

	const auto Measure = [Settings](const FSLDryingAir& Air, const FSLSunExposure& Exposure)
	{
		FSLWaterAccounts Water(*Settings);
		Water.SetWater(1.0, 0.0);
		return MeasureSec(Water, 0.0, Air, /*bRising*/ false, Exposure) / SecPerMin;
	};
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("DryTime"));
	const double SunMin = Measure(Sunny, FSLSunExposure());
	const double ShadeMin = Measure(Sunny, Shade);
	Log.AddTarget(TEXT("Sonne, 30 Grad"), SunMin, TEXT("min"), 6.0);
	Log.AddTarget(TEXT("Bedeckt"), Measure(Overcast, FSLSunExposure()), TEXT("min"), 15.0);
	Log.AddTarget(TEXT("Nachts"), Measure(Night, FSLSunExposure()), TEXT("min"), 25.0);

	// Jede Stelle trocknet anders: Südhang vor Ebene vor Nordhang vor Schatten.
	const double SouthMin = Measure(Sunny, FSLSunExposure::FromNormal(FVector(0.0, 0.5, 0.866)));
	const double NorthMin = Measure(Sunny, FSLSunExposure::FromNormal(FVector(0.0, -0.5, 0.866)));
	Log.AddTarget(TEXT("Im Schatten bei Sonne"), ShadeMin, TEXT("min"), 15.0);
	Log.AddRange(TEXT("Suedhang 30 Grad"), SouthMin, TEXT("min"), 3.0, SunMin);
	Log.AddRange(TEXT("Nordhang 30 Grad"), NorthMin, TEXT("min"), SunMin + 1.0, ShadeMin - 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessSoilTest, "SL.Render.026.Soil",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWetnessSoilTest::RunTest(const FString& Parameters)
{
	using namespace SLWetnessTests;

	const USLWetnessSettings* const Settings = LoadSettings(*this);
	if (Settings == nullptr)
	{
		return false;
	}

	// 40 heiße Tage ohne Regen: Alles dörrt aus, im Schatten langsamer. Danach drei Regentage.
	FSLWaterAccounts Water(*Settings);
	Water.SetSoil(Settings->SoilCapacityMm, 0.0);
	constexpr double DayHours = 24.0;
	for (int32 Day = 0; Day < 20; ++Day)
	{
		Water.AdvanceSoil(DayHours, 0.0, 30.0);
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Soil"));
	Log.AddRange(TEXT("Wasser im Schatten nach 20 heissen Tagen"), Water.GetSoilMm(Shade), TEXT("mm"), Water.GetSoilMm() + 5.0, Settings->SoilCapacityMm);
	for (int32 Day = 0; Day < 40; ++Day)
	{
		Water.AdvanceSoil(DayHours, 0.0, 30.0);
	}
	Log.AddRange(TEXT("Duerre nach 60 Tagen"), Water.GetDrought01(), TEXT(""), 0.95, 1.0);
	for (int32 Day = 0; Day < 10; ++Day)
	{
		Water.AdvanceSoil(DayHours, 20.0, 18.0);
	}
	Log.AddRange(TEXT("Duerre nach 10 Regentagen"), Water.GetDrought01(), TEXT(""), 0.0, 0.05);

	// Ob in einem Schritt oder in vielen: gleich viel Wasser.
	FSLWaterAccounts AtOnce(*Settings);
	FSLWaterAccounts InSteps(*Settings);
	AtOnce.AdvanceSoil(48.0, 6.0, 22.0);
	for (int32 Step = 0; Step < 480; ++Step)
	{
		InSteps.AdvanceSoil(0.1, 6.0 / 480.0, 22.0);
	}
	Log.AddTarget(TEXT("Zwei Tage in einem Schritt"), AtOnce.GetSoilMm(), TEXT("mm"), InSteps.GetSoilMm(), 0.01);

	// Speichern und laden.
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Water.SetWater(0.4, 0.7);
	Water.Serialize(Writer);
	FSLWaterAccounts Loaded(*Settings);
	FMemoryReader Reader(Bytes);
	Loaded.Serialize(Reader);
	TestEqual(TEXT("Geladene Naesse"), Loaded.GetWet01(), 0.4);
	TestEqual(TEXT("Geladene Pfuetzen"), Loaded.GetFill01(Shade), 0.7);
	TestEqual(TEXT("Geladenes Bodenwasser"), Loaded.GetSoilMm(), Water.GetSoilMm());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessGroundTest, "SL.Render.026.Ground",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWetnessGroundTest::RunTest(const FString& Parameters)
{
	using namespace SLWetnessTests;

	const USLWetnessSettings* const Settings = LoadSettings(*this);
	if (Settings == nullptr)
	{
		return false;
	}
	const auto MakeState = [this, Settings](const TCHAR* Surface, float MoisturePct)
	{
		FSLSurfaceState State;
		const FSLSoilRow* const Soil = Settings->FindSoil(GetSurfaceTag(Surface));
		if (TestNotNull(*FString::Printf(TEXT("Zeile fuer %s"), Surface), Soil))
		{
			const FSLSoilPoint Point = Soil->GetPoint(MoisturePct);
			State.StiffnessKpa = Point.StiffnessKpa;
			State.SoftDepthCm = Point.SoftDepthCm;
			State.Friction = Point.FrictionFactor;
		}
		return State;
	};
	constexpr float ShoeKpa = 60.0f;
	constexpr float WheelN = 3700.0f;
	constexpr float WheelWidthCm = 22.0f;
	constexpr float WheelRadiusCm = 33.0f;

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Ground"));
	TestEqual(TEXT("Asphalt gibt nicht nach"), FSLSurfaceState().GetSinkCm(ShoeKpa), 0.0f);
	Log.AddRange(TEXT("Schuh auf trockener Erde"), MakeState(TEXT("Dirt"), 0.0f).GetSinkCm(ShoeKpa), TEXT("cm"), 0.0, 0.2);
	Log.AddRange(TEXT("Schuh in nasser Erde"), MakeState(TEXT("Dirt"), 95.0f).GetSinkCm(ShoeKpa), TEXT("cm"), 1.0, 3.0);
	Log.AddRange(TEXT("Schuh im tiefen Matsch"), MakeState(TEXT("Mud"), 100.0f).GetSinkCm(ShoeKpa), TEXT("cm"), 3.5, 8.0);
	// Am Strand geht es sich nahe am Wasser am besten.
	const FSLSurfaceState DrySand = MakeState(TEXT("Sand"), 0.0f);
	const FSLSurfaceState DampSand = MakeState(TEXT("Sand"), 40.0f);
	Log.AddRange(TEXT("Schuh im trockenen Sand"), DrySand.GetSinkCm(ShoeKpa), TEXT("cm"), DampSand.GetSinkCm(ShoeKpa) + 0.5, 3.0);

	// Autos: Trockene Wiese rollt fast wie Schotter, tiefer Matsch hält sie beinahe fest.
	Log.AddRange(TEXT("Reifen im tiefen Matsch"), MakeState(TEXT("Mud"), 100.0f).GetTireSinkCm(WheelN, WheelWidthCm, WheelRadiusCm), TEXT("cm"), 4.0, 14.0);
	Log.AddRange(TEXT("Rollwiderstand im tiefen Matsch"), MakeState(TEXT("Mud"), 100.0f).GetTireResistance(WheelN, WheelWidthCm, WheelRadiusCm), TEXT(""), 0.12, 0.4);
	Log.AddRange(TEXT("Rollwiderstand auf trockener Wiese"), MakeState(TEXT("Grass"), 10.0f).GetTireResistance(WheelN, WheelWidthCm, WheelRadiusCm), TEXT(""), 0.013, 0.03);

	// Mehr Wasser macht Erde nie fester, und mehr Last sinkt nie weniger ein.
	float LastSinkCm = 0.0f;
	for (int32 Percent = 0; Percent <= 100; Percent += 5)
	{
		const float SinkCm = MakeState(TEXT("Dirt"), static_cast<float>(Percent)).GetSinkCm(ShoeKpa);
		TestTrue(FString::Printf(TEXT("Erde bei %d %% Feuchte"), Percent), SinkCm >= LastSinkCm);
		LastSinkCm = SinkCm;
	}
	const FSLSurfaceState Soft = MakeState(TEXT("Grass"), 90.0f);
	TestTrue(TEXT("Ein beladenes Auto sinkt tiefer ein"), Soft.GetTireSinkCm(2.0f * WheelN, WheelWidthCm, WheelRadiusCm) > Soft.GetTireSinkCm(WheelN, WheelWidthCm, WheelRadiusCm));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessRoofDryTest, "SL.Render.026.RoofDry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWetnessRoofDryTest::RunTest(const FString& Parameters)
{
	using namespace SLWetnessTests;

	const FWetRoad Road(*this);
	if (!Road.bReady)
	{
		return false;
	}
	// Vordach, 4 x 4 m in 3 m Höhe, und eine hohe Wand im Süden.
	Road.Rig.AddBlock(FVector(0.0, 0.0, 310.0), FRotator::ZeroRotator, FVector(200.0, 200.0, 10.0));
	Road.Rig.AddBlock(FVector(1500.0, 600.0, 500.0), FRotator::ZeroRotator, FVector(400.0, 20.0, 500.0));
	Road.Wetness->SetWater(1.0, 1.0);
	Road.Wetness->TraceAllRoofs();

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("RoofDry"));
	const auto GetWetPct = [&Road](double X, double Y) { return 100.0 * Road.Wetness->GetWet01At(FVector(X, Y, 0.0), FVector::UpVector); };
	Log.AddRange(TEXT("Mitte unter dem Vordach"), GetWetPct(0.0, 0.0), TEXT("%"), 0.0, 0.0);
	Log.AddRange(TEXT("1 m unter dem Rand"), GetWetPct(100.0, 0.0), TEXT("%"), 0.0, 0.0);
	Log.AddRange(TEXT("1 m neben dem Vordach"), GetWetPct(300.0, 0.0), TEXT("%"), 100.0, 100.0);
	double LastPct = 0.0;
	double LargestStepPct = 0.0;
	for (double X = 100.0; X <= 300.0; X += 5.0)
	{
		const double Pct = GetWetPct(X, 0.0);
		LargestStepPct = FMath::Max(LargestStepPct, FMath::Abs(Pct - LastPct));
		LastPct = Pct;
	}
	Log.AddRange(TEXT("Groesster Sprung auf 5 cm am Rand"), LargestStepPct, TEXT("%"), 0.0, 10.5);

	// Nördlich der Wand liegt mittags Schatten, daneben scheint die Sonne.
	TestTrue(TEXT("Schatten hinter der Wand"), Road.Wetness->GetRoofs().GetExposure(FVector(1500.0, 400.0, 0.0), FVector::UpVector).Noon < 0.01);
	TestTrue(TEXT("Sonne vor der Wand"), Road.Wetness->GetRoofs().GetExposure(FVector(1500.0, 900.0, 0.0), FVector::UpVector).Noon > 0.99);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessPuddleDepthTest, "SL.Render.026.PuddleDepth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWetnessPuddleDepthTest::RunTest(const FString& Parameters)
{
	using namespace SLWetnessTests;

	// Leicht geneigter Platz mit 100 Senken und 100 Kuppen im Wechsel, je 1 m breit.
	constexpr int32 PlaceCount = 10;
	constexpr double SpacingCm = 600.0;
	constexpr double RadiusCm = 100.0;
	constexpr double Slope01 = 0.004;
	FSLPuddleGround Ground;
	Ground.ColumnCount = USLPuddleMask::CellCount;
	Ground.RowCount = USLPuddleMask::CellCount;
	Ground.SpacingCm = USLPuddleMask::CellCm;
	Ground.FirstPoint = FVector2D(0.5, 0.5) * Ground.SpacingCm;
	Ground.HeightsCm.SetNumZeroed(Ground.ColumnCount * Ground.RowCount);
	Ground.Surfaces.Init(GetSurfaceIndex(TEXT("Asphalt")), Ground.HeightsCm.Num());
	const auto GetCenter = [](int32 Index, bool bHill)
	{
		return FVector2D((Index % PlaceCount + (bHill ? 1.0 : 0.5)) * SpacingCm, (Index / PlaceCount + 0.5) * SpacingCm);
	};
	const auto GetDepth = [](int32 Index) { return 1.0 + 0.07 * Index; };
	for (int32 Index = 0; Index < Ground.HeightsCm.Num(); ++Index)
	{
		const FVector2D Place = Ground.FirstPoint + FVector2D(Index % Ground.ColumnCount, Index / Ground.ColumnCount) * Ground.SpacingCm;
		double HeightCm = Place.X * Slope01;
		for (int32 Spot = 0; Spot < PlaceCount * PlaceCount; ++Spot)
		{
			for (const bool bHill : { false, true })
			{
				const double Near01 = 1.0 - (Place - GetCenter(Spot, bHill)).Size() / RadiusCm;
				HeightCm += Near01 > 0.0 ? (bHill ? 1.0 : -1.0) * GetDepth(Spot) * FMath::SmoothStep(0.0, 1.0, Near01) : 0.0;
			}
		}
		Ground.HeightsCm[Index] = static_cast<float>(HeightCm);
	}
	const TArray<float> Hollows = FSLPuddleFinder::FindHollows(Ground);

	const FWetRoad Road(*this);
	if (!Road.bReady)
	{
		return false;
	}
	TArray<uint8> Bytes;
	for (const float HollowCm : Hollows)
	{
		Bytes.Add(USLPuddleMask::ToByte(HollowCm));
	}
	USLPuddleMask* const Mask = NewObject<USLPuddleMask>();
	Mask->Pack(FIntPoint(0, 0), Bytes);
	Road.Wetness->AddPuddles(*Mask);
	Road.Wetness->SetWater(1.0, 1.0);

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("PuddleDepth"));
	double DeepestCm = 0.0;
	double ShallowestCm = UE_DOUBLE_BIG_NUMBER;
	double OnHillsCm = 0.0;
	for (int32 Spot = 0; Spot < PlaceCount * PlaceCount; ++Spot)
	{
		const double DepthCm = Road.Wetness->GetDepthCmAt(FVector(GetCenter(Spot, /*bHill*/ false), 0.0));
		DeepestCm = FMath::Max(DeepestCm, DepthCm);
		ShallowestCm = FMath::Min(ShallowestCm, DepthCm);
		OnHillsCm = FMath::Max(OnHillsCm, Road.Wetness->GetDepthCmAt(FVector(GetCenter(Spot, /*bHill*/ true), 0.0)));
	}
	Log.AddTarget(TEXT("Tiefste Pfuetze"), DeepestCm, TEXT("cm"), 3.0);
	Log.AddRange(TEXT("Flachste Pfuetze"), ShallowestCm, TEXT("cm"), 0.05, 3.0);
	Log.AddRange(TEXT("Wasser auf Kuppen"), OnHillsCm, TEXT("cm"), 0.0, 0.0);
	Log.AddRange(TEXT("Groesse der gepackten Karte"), Mask->GetByteCount() / 1024.0, TEXT("KB"), 0.0, 64.0);

	// Gras lässt das Wasser versickern.
	Ground.Surfaces.Init(GetSurfaceIndex(TEXT("Grass")), Ground.HeightsCm.Num());
	TestTrue(TEXT("Keine Pfuetzen im Gras"), !FSLPuddleFinder::FindHollows(Ground).ContainsByPredicate([](float HollowCm) { return HollowCm > 0.0f; }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessAquaplaningTest, "SL.Render.026.Aquaplaning",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWetnessAquaplaningTest::RunTest(const FString& Parameters)
{
	using namespace SLWetnessTests;

	const FWetRoad Road(*this);
	if (!Road.bReady)
	{
		return false;
	}
	// 2 cm tiefe Senke, 10 m breit.
	const FVector Middle(1000.0, 1000.0, 0.0);
	TArray<uint8> Bytes;
	Bytes.SetNumZeroed(USLPuddleMask::CellCount * USLPuddleMask::CellCount);
	constexpr int32 FirstCell = 20;
	constexpr int32 LastCell = 59;
	for (int32 Row = FirstCell; Row <= LastCell; ++Row)
	{
		for (int32 Column = FirstCell; Column <= LastCell; ++Column)
		{
			Bytes[Row * USLPuddleMask::CellCount + Column] = USLPuddleMask::ToByte(2.0);
		}
	}
	USLPuddleMask* const Mask = NewObject<USLPuddleMask>();
	Mask->Pack(FIntPoint(0, 0), Bytes);
	Road.Wetness->AddPuddles(*Mask);

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Aquaplaning"));
	Log.AddTarget(TEXT("Trocken"), Road.Query(Middle).GetFriction(90.0f), TEXT(""), 1.0);
	Road.Wetness->SetWater(1.0, 1.0);
	const FSLSurfaceState Deep = Road.Query(Middle);
	Log.AddTarget(TEXT("Tiefe"), Deep.WaterDepthCm, TEXT("cm"), 2.0);
	Log.AddTarget(TEXT("90 km/h durch 2 cm"), Deep.GetFriction(90.0f), TEXT(""), 0.25);
	Log.AddTarget(TEXT("50 km/h durch 2 cm"), Deep.GetFriction(50.0f), TEXT(""), 0.69);
	Log.AddTarget(TEXT("90 km/h neben der Pfuetze"), Road.Query(Middle + FVector(0.0, 2000.0, 0.0)).GetFriction(90.0f), TEXT(""), 0.69);

	// Kein Ruck am Lenkrad: Über den Rand ändert sich der Reibwert nur schrittweise.
	const double EdgeY = FirstCell * USLPuddleMask::CellCm;
	float LargestStep = 0.0f;
	float Last = Road.Query(FVector(1000.0, EdgeY - 60.0, 0.0)).GetFriction(90.0f);
	for (double Y = EdgeY - 60.0; Y <= EdgeY + 60.0; Y += 2.5)
	{
		const float Friction = Road.Query(FVector(1000.0, Y, 0.0)).GetFriction(90.0f);
		LargestStep = FMath::Max(LargestStep, FMath::Abs(Friction - Last));
		Last = Friction;
	}
	Log.AddRange(TEXT("Groesster Sprung auf 2,5 cm am Rand"), LargestStep, TEXT(""), 0.0, 0.1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessBrakeTest, "SL.Render.026.BrakeWetReal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWetnessBrakeTest::RunTest(const FString& Parameters)
{
	using namespace SLWetnessTests;

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("BrakeWetReal"));
	for (const bool bWet : { false, true })
	{
		constexpr int32 RunCount = 3;
		for (int32 Run = 1; Run <= RunCount; ++Run)
		{
			FWetRoad Road(*this);
			ASLVehicle* const Vehicle = Road.bReady ? Road.Rig.SpawnVehicle(*this) : nullptr;
			if (Vehicle == nullptr)
			{
				return false;
			}
			// Nur Nässe, keine Pfützen. Der Rest kommt von derselben Abfrage wie im Spiel.
			Road.Wetness->SetWater(bWet ? 1.0 : 0.0, 0.0);
			Log.AddTarget(FString::Printf(TEXT("Lauf %d: Bremsweg aus 100 km/h, %s"), Run, bWet ? TEXT("nass") : TEXT("trocken")),
				Road.Rig.MeasureBraking(*Vehicle, 100.0).DistanceM, TEXT("m"), bWet ? 55.0 : 38.0);
		}
	}
	return true;
}

#endif
