// Tests für Modul 021 (Beleuchtung) ohne Grafikkarte. Start über Tools/Test.ps1 -Filter SL.Render.021
// GpuCost steht in SLLightGpuTests.cpp und braucht einen eigenen Lauf.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/DirectionalLightComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SLClockSettings.h"
#include "SLCloudController.h"
#include "SLLightSettings.h"
#include "SLSkyRig.h"
#include "SLSunMath.h"
#include "SLTestGame.h"
#include "SLWorldClockSubsystem.h"

namespace SLLightTests
{
	/** SkyRig in einer leeren Welt. */
	struct FRigWorld
	{
		explicit FRigWorld(FAutomationTestBase& Test)
		{
			if (ASLSkyRig::LoadSettings().Curve.IsEmpty())
			{
				Test.AddError(TEXT("DA_LightSettings fehlt oder ist leer. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
				return;
			}
			Rig = Game.GetWorld()->SpawnActor<ASLSkyRig>();
			if (Test.TestNotNull(TEXT("SkyRig"), Rig))
			{
				// Alle Vorgaben von Modul 021 gelten für wolkenlosen Himmel.
				Rig->GetClouds()->SetSky(FSLSkyState(), 0.0f);
			}
		}

		double GetSunHeightDeg() const { return USLSunMath::GetHeightDeg(ASLSkyRig::GetDirectionTo(Rig->GetSunLight())); }

		/** Stellt den Vormittag so ein, dass die Sonne HeightDeg hoch steht. */
		void ApplyMorning(double HeightDeg) const
		{
			double From = 0.0;
			double To = 12.0;
			for (int32 Step = 0; Step < 30; ++Step)
			{
				const double Middle = (From + To) / 2.0;
				Rig->ApplyTime(Middle);
				(GetSunHeightDeg() < HeightDeg ? From : To) = Middle;
			}
		}

		FSLTestGame Game;
		ASLSkyRig* Rig = nullptr;
	};

	/** Ähnlichste Farbtemperatur (Formel von McCamy). */
	double GetTemperatureKelvin(const FLinearColor& Color)
	{
		const double X = 0.4124 * Color.R + 0.3576 * Color.G + 0.1805 * Color.B;
		const double Y = 0.2126 * Color.R + 0.7152 * Color.G + 0.0722 * Color.B;
		const double Z = 0.0193 * Color.R + 0.1192 * Color.G + 0.9505 * Color.B;
		const double Sum = X + Y + Z;
		const double N = (X / Sum - 0.3320) / (0.1858 - Y / Sum);
		return ((449.0 * N + 3525.0) * N + 6823.3) * N + 5520.33;
	}

	double GetAngleDeg(const FVector& From, const FVector& To)
	{
		return FMath::RadiansToDegrees(FMath::Atan2(FVector::CrossProduct(From, To).Size(), FVector::DotProduct(From, To)));
	}

	/**
	 * Sonnenhöhe in Grad zu jeder vollen Stunde wahrer Ortszeit auf 33 Grad Nord im Jahr 2026, ohne Lichtbrechung.
	 * Unabhängig gerechnet mit der Astronomie-Bibliothek PyEphem 4.2.1.
	 */
	struct FSunTable
	{
		int32 YearDay;
		double HeightDeg[24];
	};
	const FSunTable SunTables[] =
	{
		{ 80, { -56.85, -53.96, -46.45, -36.26, -24.68, -12.42, 0.12, 12.67, 24.95, 36.57, 46.82, 54.41,
			57.35, 54.44, 46.88, 36.63, 25.03, 12.76, 0.23, -12.30, -24.52, -36.06, -46.19, -53.62 } },
		{ 172, { -33.56, -31.77, -26.72, -19.11, -9.67, 1.01, 12.52, 24.58, 36.97, 49.53, 62.01, 73.72,
			80.44, 73.72, 62.01, 49.53, 36.97, 24.58, 12.52, 1.01, -9.67, -19.11, -26.72, -31.77 } },
		{ 355, { -80.43, -73.68, -61.97, -49.49, -36.93, -24.54, -12.49, -0.98, 9.69, 19.12, 26.73, 31.78,
			33.56, 31.78, 26.73, 19.12, 9.69, -0.98, -12.49, -24.54, -36.94, -49.49, -61.97, -73.68 } }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSunLuxTest, "SL.Render.021.SunLux",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSunLuxTest::RunTest(const FString& Parameters)
{
	const SLLightTests::FRigWorld World(*this);
	if (World.Rig == nullptr)
	{
		return false;
	}
	UDirectionalLightComponent& Sun = World.Rig->GetSunLight();

	World.Rig->ApplyTime(12.0);
	const double NoonLux = World.Rig->GetGroundLux();
	AddInfo(FString::Printf(TEXT("12 Uhr: %.0f lx bei %.1f Grad"), NoonLux, World.GetSunHeightDeg()));
	TestTrue(TEXT("100.000 lx um 12 Uhr, hoechstens 5 % daneben"), FMath::Abs(NoonLux - 100000.0) <= 5000.0);
	TestTrue(TEXT("Mittags rund 5.500 K"), FMath::Abs(SLLightTests::GetTemperatureKelvin(World.Rig->GetTransmittance(Sun)) - 5500.0) <= 300.0);

	World.ApplyMorning(10.0);
	const double LowSunLux = World.Rig->GetGroundLux();
	AddInfo(FString::Printf(TEXT("10 Grad: %.0f lx"), LowSunLux));
	TestTrue(TEXT("Rund 20.000 lx bei 10 Grad"), FMath::Abs(LowSunLux - 20000.0) <= 2000.0);

	World.ApplyMorning(5.0);
	TestTrue(TEXT("Rund 2.500 K bei 5 Grad"), FMath::Abs(SLLightTests::GetTemperatureKelvin(World.Rig->GetTransmittance(Sun)) - 2500.0) <= 300.0);

	World.ApplyMorning(-1.1);
	TestTrue(TEXT("Unter -1 Grad kein direktes Sonnenlicht"), Sun.DiffuseScale == 0.0f && Sun.SpecularScale == 0.0f && !Sun.CastShadows);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSunAngleTest, "SL.Render.021.SunAngle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSunAngleTest::RunTest(const FString& Parameters)
{
	constexpr double LatitudeDeg = 33.0;
	double MaxErrorDeg = 0.0;
	for (const SLLightTests::FSunTable& Table : SLLightTests::SunTables)
	{
		for (int32 Hour = 0; Hour < 24; ++Hour)
		{
			const double HeightDeg = USLSunMath::GetHeightDeg(USLSunMath::GetSunDirection(LatitudeDeg, Table.YearDay, Hour));
			MaxErrorDeg = FMath::Max(MaxErrorDeg, FMath::Abs(HeightDeg - Table.HeightDeg[Hour]));
		}
	}
	TestTrue(TEXT("Hoechstens 0,5 Grad neben der Tabelle"), MaxErrorDeg <= 0.5);
	TestTrue(TEXT("Morgens steht die Sonne im Osten (+X)"), USLSunMath::GetSunDirection(LatitudeDeg, 80, 6.0).X > 0.99);
	TestTrue(TEXT("Mittags steht die Sonne im Sueden (+Y)"), USLSunMath::GetSunDirection(LatitudeDeg, 80, 12.0).Y > 0.5);

	const SLLightTests::FRigWorld World(*this);
	if (World.Rig == nullptr)
	{
		return false;
	}
	// Ein ganzer Tag mit 60 Bildern je Sekunde
	const double HoursPerFrame = 24.0 / (GetDefault<USLClockSettings>()->MinutesPerDay * 60.0 * 60.0);
	const int32 FrameCount = FMath::RoundToInt32(24.0 / HoursPerFrame);
	double MaxStepDeg = 0.0;
	double MaxLagDeg = 0.0;
	FVector Last;
	for (int32 Frame = 0; Frame <= FrameCount; ++Frame)
	{
		const double Hours = Frame * HoursPerFrame;
		World.Rig->ApplyTime(Hours);
		const FVector Now = ASLSkyRig::GetDirectionTo(World.Rig->GetSunLight());
		const int32 Day = FMath::FloorToInt32(Hours / 24.0);
		const FVector Exact = USLSunMath::GetSunDirection(LatitudeDeg, 80 + Day, Hours - Day * 24.0);
		MaxStepDeg = Frame > 0 ? FMath::Max(MaxStepDeg, SLLightTests::GetAngleDeg(Last, Now)) : 0.0;
		MaxLagDeg = FMath::Max(MaxLagDeg, SLLightTests::GetAngleDeg(Now, Exact));
		Last = Now;
	}
	AddInfo(FString::Printf(TEXT("Groesster Fehler %.3f Grad, groesster Schritt je Bild %.4f Grad"), MaxErrorDeg, MaxStepDeg));
	// Ein Tausendstel Grad Luft für die Rundung der Drehung
	TestTrue(TEXT("Je Bild hoechstens 0,05 Grad"), MaxStepDeg <= 0.051);
	TestTrue(TEXT("Das Licht folgt dem Sonnenstand"), MaxLagDeg <= 0.05);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNightLevelTest, "SL.Render.021.NightLevel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLNightLevelTest::RunTest(const FString& Parameters)
{
	const SLLightTests::FRigWorld World(*this);
	USLWorldClockSubsystem* const Clock = World.Game.GetWorld()->GetSubsystem<USLWorldClockSubsystem>();
	if (World.Rig == nullptr || !TestNotNull(TEXT("Weltuhr"), Clock))
	{
		return false;
	}

	// Die Testwelt startet kein Spiel. Deshalb meldet sich die Uhr hier von Hand als Dienst an.
	Clock->OnWorldBeginPlay(*World.Game.GetWorld());
	World.Rig->DispatchBeginPlay();

	// Die Welt tickt hier nicht. Den neuen Himmel bringt also allein SL.Event.Time.HourChanged.
	Clock->AdvanceHours(24.0 - Clock->GetTotalGameHours());
	const double FullMoonLux = World.Rig->GetGroundLux();
	AddInfo(FString::Printf(TEXT("Mitternacht bei Vollmond: %.3f lx"), FullMoonLux));
	TestTrue(TEXT("0,2 lx um Mitternacht bei Vollmond, hoechstens 0,05 lx daneben"), FMath::Abs(FullMoonLux - 0.2) <= 0.05);
	TestTrue(TEXT("Der Mond wirft die Schatten"), World.Rig->GetMoonLight().CastShadows && !World.Rig->GetSunLight().CastShadows);

	// Ein Viertel weiter ist Halbmond. Um 4 Uhr steht er hoch am Himmel, die Sonne noch tief unter dem Horizont.
	const double QuarterHours = ASLSkyRig::LoadSettings().MoonPeriodDays / 4.0 * 24.0;
	constexpr double MorningHours = 4.0;
	Clock->AdvanceHours(QuarterHours + MorningHours);
	const double HalfMoonLux = World.Rig->GetGroundLux();
	AddInfo(FString::Printf(TEXT("4 Uhr bei Halbmond: %.4f lx"), HalfMoonLux));
	TestTrue(TEXT("Halbmond gibt mehr als die Sterne und hoechstens ein Viertel des Vollmonds"), HalfMoonLux > 0.003 && HalfMoonLux <= 0.05);

	// Noch ein Viertel weiter ist Neumond.
	Clock->AdvanceHours(QuarterHours - MorningHours);
	const double NewMoonLux = World.Rig->GetGroundLux();
	AddInfo(FString::Printf(TEXT("Mitternacht bei Neumond: %.4f lx"), NewMoonLux));
	TestTrue(TEXT("Sternenlicht ueber 0 und hoechstens 0,002 lx"), NewMoonLux > 0.0 && NewMoonLux <= 0.00201);

	World.Rig->Destroy();
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNoPopTest, "SL.Render.021.NoPop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLNoPopTest::RunTest(const FString& Parameters)
{
	const SLLightTests::FRigWorld World(*this);
	if (World.Rig == nullptr)
	{
		return false;
	}

	// Eine Messung je echter Sekunde bei Zeitfaktor 1
	const int32 SecondCount = FMath::RoundToInt32(GetDefault<USLClockSettings>()->MinutesPerDay * 60.0f);
	const double MoonPeriodDays = ASLSkyRig::LoadSettings().MoonPeriodDays;

	// Vollmond, Halbmond und Neumond: Der Mond geht jedes Mal zu einer anderen Zeit auf und unter.
	for (const double StartDay : { 0.0, MoonPeriodDays / 4.0, MoonPeriodDays / 2.0 })
	{
		double MaxChange01 = 0.0;
		double WorstHour = 0.0;
		double LastLux = 0.0;
		for (int32 Second = 0; Second <= SecondCount; ++Second)
		{
			const double Hour = 24.0 * Second / SecondCount;
			World.Rig->ApplyTime(StartDay * 24.0 + Hour);
			const double Lux = World.Rig->GetGroundLux();
			if (!TestTrue(TEXT("Nie ganz dunkel"), Lux > 0.0))
			{
				return false;
			}
			const double Change01 = Second > 0 ? FMath::Abs(Lux - LastLux) / FMath::Max(Lux, LastLux) : 0.0;
			if (Change01 > MaxChange01)
			{
				MaxChange01 = Change01;
				WorstHour = Hour;
			}
			LastLux = Lux;
		}
		AddInfo(FString::Printf(TEXT("Ab Spieltag %.0f: hoechstens %.1f %% je Sekunde, um %.2f Uhr"), StartDay, MaxChange01 * 100.0, WorstHour));
		TestTrue(TEXT("Hoechstens 10 % je Sekunde"), MaxChange01 <= 0.10);
	}
	return !HasAnyErrors();
}

#endif
