// Tests für Modul 022 (Himmel und Wolken) ohne Grafikkarte. Start über Tools/Test.ps1 -Filter SL.Render.022
// GpuCost steht in SLSkyGpuTests.cpp und braucht einen eigenen Lauf.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "SLCloudController.h"
#include "SLCloudSettings.h"
#include "SLLightSettings.h"
#include "SLMeasureLog.h"
#include "SLSkyDef.h"
#include "SLSkyRig.h"
#include "SLSunMath.h"
#include "SLTestGame.h"
#include "SLWeatherSubsystem.h"

namespace SLSkyTests
{
	const TCHAR* const MeasureFolder = TEXT("022_Himmel-und-Wolken");
	const TCHAR* const AssetFolder = TEXT("/Game/SL/Render/022_Himmel-und-Wolken");

	/** Bildrate aus Master 5. */
	constexpr double FrameSec = 1.0 / 60.0;

	/** Mittags am 21. März auf 33 Grad Nord: 57 Grad hoch im Süden. */
	const FVector NoonSun(0.0, 0.545, 0.838);

	/** SkyRig in einer leeren Welt, mit den echten Assets und wolkenlos. */
	struct FSkyWorld
	{
		explicit FSkyWorld(FAutomationTestBase& Test)
		{
			if (USLCloudController::LoadSettings().WeatherPixels.IsEmpty())
			{
				Test.AddError(TEXT("DA_CloudSettings fehlt oder ist leer. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
				return;
			}
			if (USLWeatherSubsystem* const Weather = Game.GetWorld()->GetSubsystem<USLWeatherSubsystem>())
			{
				// Ruhige Luft. Sonst messen die Tests, wie schnell die Wolken ziehen, statt wie weich sie wechseln.
				Weather->RequestWeather(ESLWeather::Clear, 0.0f);
			}
			Rig = Game.GetWorld()->SpawnActor<ASLSkyRig>();
			if (Test.TestNotNull(TEXT("SkyRig"), Rig))
			{
				Rig->GetClouds()->SetSky(FSLSkyState(), 0.0f);
			}
		}

		USLCloudController& GetClouds() const { return *Rig->GetClouds(); }

		void Advance(double Seconds, const FVector& Camera) const { GetClouds().Advance(Rig->GetCloudLayer(), Seconds, Camera); }

		FSLTestGame Game;
		ASLSkyRig* Rig = nullptr;
	};

	/** nullptr mit Testfehler, wenn das Himmelsbild fehlt. */
	const USLSkyDef* LoadSky(FAutomationTestBase& Test, const TCHAR* Name)
	{
		const FString AssetName = FString(TEXT("DA_Sky_")) + Name;
		const FString Package = FString(AssetFolder) / AssetName;
		const USLSkyDef* const Sky = FPackageName::DoesPackageExist(Package) ? LoadObject<USLSkyDef>(nullptr, *(Package + TEXT(".") + AssetName)) : nullptr;
		Test.TestNotNull(*AssetName, Sky);
		return Sky;
	}

	/** Punkte am Boden, quer über eine Fläche von 60 x 60 km. Der krumme Abstand trifft jede Stelle der Wetterkarte einmal. */
	TArray<FVector> MakeGroundPoints(int32 CountPerSide)
	{
		constexpr double StepCm = 6000000.0;
		TArray<FVector> Points;
		for (int32 Y = 0; Y < CountPerSide; ++Y)
		{
			for (int32 X = 0; X < CountPerSide; ++X)
			{
				Points.Add(FVector((X + 0.37 * Y / CountPerSide) * StepCm / CountPerSide, (Y + 0.61 * X / CountPerSide) * StepCm / CountPerSide, 0.0));
			}
		}
		return Points;
	}

	double GetMeanShare(const FSLCloudField& Field, const TArray<FVector>& Points)
	{
		double Sum = 0.0;
		for (const FVector& Point : Points)
		{
			Sum += Field.GetSunShare01(Point, NoonSun);
		}
		return Sum / Points.Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSkyCoverageTest, "SL.Render.022.Coverage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSkyCoverageTest::RunTest(const FString& Parameters)
{
	const SLSkyTests::FSkyWorld World(*this);
	if (World.Rig == nullptr)
	{
		return false;
	}
	FSLMeasureLog Log(*this, SLSkyTests::MeasureFolder, TEXT("Coverage"));
	const TArray<FVector> Points = SLSkyTests::MakeGroundPoints(64);

	struct FCase
	{
		float Coverage01;
		double SunShare;
	};
	for (const FCase& Case : { FCase{ 0.0f, 1.0 }, FCase{ 0.5f, 0.60 }, FCase{ 1.0f, 0.15 } })
	{
		FSLSkyState State;
		State.Coverage01 = Case.Coverage01;
		World.GetClouds().SetSky(State, 0.0f);
		const FSLCloudField& Field = World.GetClouds().GetField();
		const FString Name = FString::Printf(TEXT("Bedeckung %.0f %%"), Case.Coverage01 * 100.0f);
		Log.AddTarget(Name + TEXT(", gemessen an 4.096 Orten"), SLSkyTests::GetMeanShare(Field, Points), TEXT("Anteil"), Case.SunShare, 0.10);
		Log.AddTarget(Name + TEXT(", Mittelwert fuer GetGroundLux"), Field.GetMeanSunShare01(SLSkyTests::NoonSun), TEXT("Anteil"), Case.SunShare, 0.10);
	}

	// Mehr Wolken dürfen den Boden nie heller machen.
	double LastShare = 1.0;
	for (int32 Percent = 0; Percent <= 100; Percent += 5)
	{
		FSLSkyState State;
		State.Coverage01 = Percent / 100.0f;
		World.GetClouds().SetSky(State, 0.0f);
		const double Share = World.GetClouds().GetField().GetMeanSunShare01(SLSkyTests::NoonSun);
		TestTrue(FString::Printf(TEXT("%d %% Bedeckung laesst nicht mehr Licht durch als %d %%"), Percent, Percent - 5), Share <= LastShare + UE_KINDA_SMALL_NUMBER);
		LastShare = Share;
	}

	for (const TCHAR* const Name : { TEXT("Clear"), TEXT("Fair"), TEXT("Cloudy"), TEXT("Overcast"), TEXT("Fog"), TEXT("Rain"), TEXT("Thunderstorm"), TEXT("Sandstorm") })
	{
		if (const USLSkyDef* const Sky = SLSkyTests::LoadSky(*this, Name))
		{
			World.GetClouds().SetSky(Sky->State, 0.0f);
			AddInfo(FString::Printf(TEXT("%s: %.0f %% der Sonne kommen an"), Name, 100.0 * World.GetClouds().GetField().GetMeanSunShare01(SLSkyTests::NoonSun)));
		}
	}

	// Damit das Bild zur Rechnung passt: Die Sonne wirft Wolkenschatten mit genau dieser Lichtabnahme.
	World.Rig->ApplyTime(12.0);
	const UDirectionalLightComponent& Sun = World.Rig->GetSunLight();
	const UDirectionalLightComponent& Moon = World.Rig->GetMoonLight();
	TestTrue(TEXT("Mittags wirft nur die Sonne Wolkenschatten"), Sun.bCastCloudShadows && !Moon.bCastCloudShadows);
	TestEqual(TEXT("Lichtabnahme am Boden"), Sun.CloudShadowOnSurfaceStrength, USLCloudController::LoadSettings().LightLoss01);
	World.Rig->ApplyTime(24.0);
	TestTrue(TEXT("Um Mitternacht wirft nur der Mond Wolkenschatten"), !Sun.bCastCloudShadows && Moon.bCastCloudShadows);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSkyBlendSmoothTest, "SL.Render.022.BlendSmooth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSkyBlendSmoothTest::RunTest(const FString& Parameters)
{
	constexpr float BlendSec = 120.0f;
	constexpr double MaxStep01 = 0.02;
	const SLSkyTests::FSkyWorld World(*this);
	const USLSkyDef* const Clear = SLSkyTests::LoadSky(*this, TEXT("Clear"));
	const USLSkyDef* const Overcast = SLSkyTests::LoadSky(*this, TEXT("Overcast"));
	if (World.Rig == nullptr || Clear == nullptr || Overcast == nullptr)
	{
		return false;
	}
	FSLMeasureLog Log(*this, SLSkyTests::MeasureFolder, TEXT("BlendSmooth"));
	USLCloudController& Clouds = World.GetClouds();
	const TArray<FVector> Points = SLSkyTests::MakeGroundPoints(8);

	Clouds.SetSky(Clear->State, 0.0f);
	TArray<double> LastShares;
	LastShares.Init(1.0, Points.Num());
	double LastMean = 1.0;
	double LargestStep = 0.0;
	double LargestMeanStep = 0.0;
	Clouds.SetSky(Overcast->State, BlendSec);
	const int32 FrameCount = FMath::RoundToInt32(BlendSec / SLSkyTests::FrameSec);
	for (int32 Frame = 0; Frame < FrameCount + 2; ++Frame)
	{
		World.Advance(SLSkyTests::FrameSec, FVector::ZeroVector);
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			const double Share = Clouds.GetField().GetSunShare01(Points[Index], SLSkyTests::NoonSun);
			LargestStep = FMath::Max(LargestStep, FMath::Abs(Share - LastShares[Index]) / FMath::Max(Share, LastShares[Index]));
			LastShares[Index] = Share;
		}
		const double Mean = Clouds.GetField().GetMeanSunShare01(SLSkyTests::NoonSun);
		LargestMeanStep = FMath::Max(LargestMeanStep, FMath::Abs(Mean - LastMean) / FMath::Max(Mean, LastMean));
		LastMean = Mean;
	}
	Log.AddRange(TEXT("Groesster Sprung am Boden je Bild, 64 Orte"), LargestStep * 100.0, TEXT("%"), 0.0, MaxStep01 * 100.0);
	Log.AddRange(TEXT("Groesster Sprung im Mittel der Karte je Bild"), LargestMeanStep * 100.0, TEXT("%"), 0.0, MaxStep01 * 100.0);
	TestFalse(TEXT("Nach 120 s ist der Wechsel fertig"), Clouds.IsBlending());
	TestEqual(TEXT("Bedeckung am Ende"), Clouds.GetState().Coverage01, Overcast->State.Coverage01);

	// Ein neuer Wechsel mitten im alten beginnt beim jetzigen Bild, nicht beim alten Ziel.
	Clouds.SetSky(Clear->State, BlendSec);
	World.Advance(BlendSec / 2.0, FVector::ZeroVector);
	const float Halfway = Clouds.GetState().Coverage01;
	Clouds.SetSky(Overcast->State, BlendSec);
	World.Advance(SLSkyTests::FrameSec, FVector::ZeroVector);
	TestTrue(TEXT("Kein Sprung beim Umkehren"), FMath::Abs(Clouds.GetState().Coverage01 - Halfway) <= 0.001f);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSkyStarRotationTest, "SL.Render.022.StarRotation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSkyStarRotationTest::RunTest(const FString& Parameters)
{
	const SLSkyTests::FSkyWorld World(*this);
	if (World.Rig == nullptr)
	{
		return false;
	}
	FSLMeasureLog Log(*this, SLSkyTests::MeasureFolder, TEXT("StarRotation"));

	// Drehung eines Spieltags in Schritten von 6 Minuten, gemessen am Mesh mit den Sternen.
	constexpr int32 StepCount = 240;
	constexpr double StartHour = 17.0;
	const USceneComponent& Dome = World.Rig->GetSkyDome();
	double SumDeg = 0.0;
	double LargestStepDeg = 0.0;
	double PoleShiftDeg = 0.0;
	World.Rig->ApplyTime(StartHour);
	const FVector FirstPole = Dome.GetComponentQuat().GetAxisZ();
	FQuat Last = Dome.GetComponentQuat();
	for (int32 Step = 1; Step <= StepCount; ++Step)
	{
		World.Rig->ApplyTime(StartHour + 24.0 * Step / StepCount);
		const FQuat Now = Dome.GetComponentQuat();
		const double StepDeg = FMath::RadiansToDegrees(Last.AngularDistance(Now));
		SumDeg += StepDeg;
		LargestStepDeg = FMath::Max(LargestStepDeg, StepDeg);
		PoleShiftDeg = FMath::Max(PoleShiftDeg, FMath::RadiansToDegrees(FMath::Acos(FMath::Min(1.0, FVector::DotProduct(Now.GetAxisZ(), FirstPole)))));
		Last = Now;
	}
	Log.AddRange(TEXT("Drehung in einem Spieltag"), SumDeg, TEXT("Grad"), 359.0, 361.0);
	Log.AddRange(TEXT("Groesster Schritt in 6 Minuten"), LargestStepDeg, TEXT("Grad"), 1.4, 1.6);
	Log.AddRange(TEXT("Wandern des Himmelspols"), PoleShiftDeg, TEXT("Grad"), 0.0, 0.01);

	// Am 21. März steht die Sonne im Frühlingspunkt. Der Himmelspol steht so hoch wie die geografische Breite, im Norden.
	const FQuat Noon = USLSunMath::GetStarRotation(33.0, 80, 12.0);
	const FVector Sun = USLSunMath::GetSunDirection(33.0, 80, 12.0);
	Log.AddRange(TEXT("Fruehlingspunkt neben der Sonne am 21. Maerz"), FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(Noon.GetAxisX(), Sun))), TEXT("Grad"), 0.0, 3.0);
	Log.AddRange(TEXT("Hoehe des Himmelspols"), USLSunMath::GetHeightDeg(Noon.GetAxisZ()), TEXT("Grad"), 32.99, 33.01);
	TestTrue(TEXT("Der Himmelspol steht im Norden"), Noon.GetAxisZ().Y < 0.0);

	// Sirius (101,287 Grad, -16,716 Grad) am 21. März um 20 Uhr, von Hand gerechnet: 37,5 Grad hoch, schon westlich vom Süden.
	const double AscensionRad = FMath::DegreesToRadians(101.287);
	const double DeclinationRad = FMath::DegreesToRadians(-16.716);
	const FVector Sirius(FMath::Cos(DeclinationRad) * FMath::Cos(AscensionRad), -FMath::Cos(DeclinationRad) * FMath::Sin(AscensionRad), FMath::Sin(DeclinationRad));
	const FVector Seen = USLSunMath::GetStarRotation(33.0, 80, 20.0).RotateVector(Sirius);
	Log.AddRange(TEXT("Hoehe von Sirius am 21. Maerz um 20 Uhr"), USLSunMath::GetHeightDeg(Seen), TEXT("Grad"), 37.0, 38.0);
	TestTrue(TEXT("Sirius steht im Suedwesten"), Seen.X < 0.0 && Seen.Y > 0.0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSkyMoonPhaseTest, "SL.Render.022.MoonPhase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSkyMoonPhaseTest::RunTest(const FString& Parameters)
{
	const USLLightSettings& Light = ASLSkyRig::LoadSettings();
	constexpr int32 DayCount = 28;
	constexpr int32 StepCount = DayCount * 24;
	FSLMeasureLog Log(*this, SLSkyTests::MeasureFolder, TEXT("MoonPhase"));

	int32 FullCount = 0;
	int32 NewCount = 0;
	double LargestError = 0.0;
	const auto GetAge01 = [&Light](int32 Hour) { return USLSunMath::GetMoonAge01(Hour / 24.0, Light.MoonStartAgeDays, Light.MoonPeriodDays); };
	const auto GetLit01 = [&GetAge01](int32 Hour) { return USLSunMath::GetMoonLitShare01(GetAge01(Hour)); };
	for (int32 Hour = 0; Hour < StepCount; ++Hour)
	{
		// Gipfel und Tal der Kurve. Bei zwei gleichen Nachbarn zählt nur der erste.
		const double Lit = GetLit01(Hour);
		FullCount += Lit > GetLit01(Hour - 1) && Lit >= GetLit01(Hour + 1) ? 1 : 0;
		NewCount += Lit < GetLit01(Hour - 1) && Lit <= GetLit01(Hour + 1) ? 1 : 0;

		// Der beleuchtete Anteil folgt auch aus der Stellung am Himmel: M_NightSky rechnet mit diesen beiden Richtungen.
		const int32 Day = Hour / 24;
		const FVector ToSun = USLSunMath::GetSunDirection(Light.LatitudeDeg, Light.StartYearDay + Day, Hour % 24);
		const FVector ToMoon = USLSunMath::GetMoonDirection(Light.LatitudeDeg, Light.StartYearDay + Day, Hour % 24, GetAge01(Hour));
		LargestError = FMath::Max(LargestError, FMath::Abs(0.5 * (1.0 - FVector::DotProduct(ToSun, ToMoon)) - Lit));
	}
	Log.AddTarget(TEXT("Vollmonde in 28 Spieltagen"), FullCount, TEXT("Stueck"), 1.0, 0.0);
	Log.AddTarget(TEXT("Neumonde in 28 Spieltagen"), NewCount, TEXT("Stueck"), 1.0, 0.0);
	Log.AddRange(TEXT("Phase im Bild gegen Phase im Kalender"), LargestError, TEXT("Anteil"), 0.0, 0.01);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSkyFlyThroughTest, "SL.Render.022.FlyThrough",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSkyFlyThroughTest::RunTest(const FString& Parameters)
{
	const SLSkyTests::FSkyWorld World(*this);
	const USLSkyDef* const Cloudy = SLSkyTests::LoadSky(*this, TEXT("Cloudy"));
	if (World.Rig == nullptr || Cloudy == nullptr)
	{
		return false;
	}
	const USLCloudSettings& Settings = USLCloudController::LoadSettings();
	FSLMeasureLog Log(*this, SLSkyTests::MeasureFolder, TEXT("FlyThrough"));
	USLCloudController& Clouds = World.GetClouds();
	Clouds.SetSky(Cloudy->State, 0.0f);

	// 30 km geradeaus mit 360 km/h, im unteren Drittel der Wolken.
	constexpr double SpeedCmPerSec = 10000.0;
	constexpr double RouteSec = 300.0;
	const double HeightCm = (Settings.Low.BottomM + 0.3 * Cloudy->State.TowerM) * 100.0;
	const double InsideSightM = Settings.InsideSightM;
	double InsideSec = 0.0;
	double OutsideSec = 0.0;
	double LargestStep01 = 0.0;
	double SlowestSec = 0.0;
	double WorstInsideSightM = 0.0;
	double WorstOutsideSightM = UE_BIG_NUMBER;
	int32 CloudCount = 0;
	bool bArrived = false;
	const auto GetVeil01 = [&Clouds, InsideSightM]() { return InsideSightM / Clouds.GetSightM(); };
	double LastVeil01 = 0.0;
	for (double Seconds = 0.0; Seconds < RouteSec; Seconds += SLSkyTests::FrameSec)
	{
		const FVector Camera(Seconds * SpeedCmPerSec, 1234500.0, HeightCm);
		World.Advance(SLSkyTests::FrameSec, Camera);
		const bool bInside = Clouds.GetField().GetDensityPerM(Camera) > FSLCloudField::InsideDensityPerM;
		CloudCount += bInside && InsideSec <= 0.0 ? 1 : 0;
		bArrived = bInside && bArrived;
		InsideSec = bInside ? InsideSec + SLSkyTests::FrameSec : 0.0;
		OutsideSec = bInside ? 0.0 : OutsideSec + SLSkyTests::FrameSec;

		const double Veil01 = GetVeil01();
		LargestStep01 = FMath::Max(LargestStep01, FMath::Abs(Veil01 - LastVeil01));
		LastVeil01 = Veil01;
		if (bInside && !bArrived && Clouds.GetSightM() <= InsideSightM * 1.001)
		{
			bArrived = true;
			SlowestSec = FMath::Max(SlowestSec, InsideSec);
		}
		// Ein Bild Reserve für die Rundung der Zeit
		if (InsideSec > Settings.InsideSec + 1.5 * SLSkyTests::FrameSec)
		{
			WorstInsideSightM = FMath::Max(WorstInsideSightM, Clouds.GetSightM());
		}
		if (OutsideSec > Settings.InsideSec + 1.5 * SLSkyTests::FrameSec)
		{
			WorstOutsideSightM = FMath::Min(WorstOutsideSightM, Clouds.GetSightM());
		}
	}
	Log.AddRange(TEXT("Wolken auf 30 km"), CloudCount, TEXT("Stueck"), 1.0, 100.0);
	Log.AddRange(TEXT("Bis zur kleinsten Sicht"), SlowestSec, TEXT("s"), 0.4, 0.55);
	Log.AddRange(TEXT("Schlechteste Deckung mitten in einer Wolke (Loch)"), WorstInsideSightM, TEXT("m"), 49.0, 51.0);
	Log.AddRange(TEXT("Schleier ausserhalb"), WorstOutsideSightM, TEXT("m"), 10000.0, 1000000.0);
	Log.AddRange(TEXT("Groesster Schritt je Bild (harte Kante)"), LargestStep01 * 100.0, TEXT("%"), 0.0, 5.0);
	return !HasAnyErrors();
}

#endif
