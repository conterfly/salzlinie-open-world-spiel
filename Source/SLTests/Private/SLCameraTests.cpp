// Tests für Modul 029 (Kamera) ohne Grafikkarte. Start über Tools/Test.ps1 -Filter SL.Render.029
// ExposureTime und GpuCost stehen in SLCameraGpuTests.cpp und brauchen einen eigenen Lauf.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Input/SLInputTags.h"
#include "Interfaces/SLCameraDirector.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "SLCameraMath.h"
#include "SLCameraMode.h"
#include "SLCameraSettings.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLGameplayTags.h"
#include "SLPlayerCameraManager.h"
#include "SLPlayerController.h"
#include "SLServices.h"
#include "SLTestPlayer.h"

#if WITH_EDITOR
#include "SLBlockTool.h"
#include "SLBuildingTypes.h"
#endif

namespace SLCameraTests
{
	/** Glatte 10 ms, damit sich 0,60 s genau treffen lassen. */
	constexpr float FrameSec = 0.01f;

	/** Maße einer stehenden Figur */
	constexpr float FigureRadiusCm = 35.0f;
	constexpr float FigureHalfHeightCm = 90.0f;

	/** Spieler mit Kamera und einer Figur ohne eigene Bewegung. */
	struct FCameraRig
	{
		explicit FCameraRig(FAutomationTestBase& Test)
		{
			Camera = Cast<ASLPlayerCameraManager>(Player.GetController()->PlayerCameraManager);
			if (!Test.TestNotNull(TEXT("Kamera aus DefaultGame.ini"), Camera))
			{
				return;
			}
			if (ASLPlayerCameraManager::LoadSettings().Modes.IsEmpty())
			{
				Test.AddError(TEXT("DA_CameraSettings fehlt oder ist leer. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
				return;
			}
			Figure = GetWorld().SpawnActor<AActor>();
			UCapsuleComponent* const Capsule = NewObject<UCapsuleComponent>(Figure);
			Capsule->InitCapsuleSize(FigureRadiusCm, FigureHalfHeightCm);
			Figure->SetRootComponent(Capsule);
			Capsule->RegisterComponent();
			Player.GetController()->SetViewTarget(Figure);
			Step(FrameSec);
		}

		bool IsReady() const { return Figure != nullptr; }
		UWorld& GetWorld() const { return *Player.GetController()->GetWorld(); }

		void Step(double Seconds) const
		{
			const int32 Frames = FMath::Max(1, FMath::RoundToInt32(Seconds / FrameSec));
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				Camera->UpdateCamera(FrameSec);
			}
		}

		void SetVelocity(const FVector& VelocityCmPerSec) const { Figure->GetRootComponent()->ComponentVelocity = VelocityCmPerSec; }

		/** Abstand hinter dem Drehpunkt, in Blickrichtung gemessen. Der Schulterversatz steht senkrecht dazu und zählt nicht mit. */
		double GetDistanceCm() const
		{
			const USLCameraMode* const Mode = ASLPlayerCameraManager::LoadSettings().FindMode(Camera->GetMode());
			const FVector Pivot = Figure->GetActorLocation() + FVector(0.0, 0.0, Mode != nullptr ? Mode->Values.HeightCm : 0.0);
			return FVector::DotProduct(Pivot - Camera->GetView().Location, Camera->GetView().Rotation.Vector());
		}

		FSLTestPlayer Player;
		ASLPlayerCameraManager* Camera = nullptr;
		AActor* Figure = nullptr;
	};

	bool IsSameView(const FSLCameraView& Left, const FSLCameraView& Right)
	{
		return Left.Location.Equals(Right.Location, 0.1) && Left.Rotation.Equals(Right.Rotation, 0.01) && FMath::IsNearlyEqual(Left.FovDeg, Right.FovDeg, 0.01f);
	}
}

#if WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNoWallClipTest, "SL.Render.029.NoWallClip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNoWallClipTest::RunTest(const FString& Parameters)
{
	using namespace SLCameraTests;

	constexpr int32 PlaceCount = 500;
	constexpr int32 FramesPerTurn = 60;
	const FCameraRig Rig(*this);
	const TArray<const USLBuildingDef*> Buildings = USLBlockTool::LoadBuildings();
	FString Problem;
	if (!Rig.IsReady() || Buildings.IsEmpty() || USLBlockTool::Build(Rig.GetWorld(), FVector::ZeroVector, Buildings, Problem) == nullptr)
	{
		AddError(FString::Printf(TEXT("Kein Strassenblock: %s"), *Problem));
		return false;
	}

	const UWorld& World = Rig.GetWorld();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLCameraTest), /*bTraceComplex*/ false, Rig.Figure);
	const FCollisionShape Body = FCollisionShape::MakeCapsule(FigureRadiusCm, FigureHalfHeightCm);
	const USLCameraSettings& Settings = ASLPlayerCameraManager::LoadSettings();
	const FGameplayTag Modes[] = { SLTags::Camera_OnFoot, SLTags::Camera_Vehicle, SLTags::Camera_Aim, SLTags::Camera_Interior };
	const double HalfLengthCm = FSLStreetDims::BlockLengthCm / 2.0 + FSLStreetDims::SidewalkWidthCm + FSLStreetDims::RoadWidthCm;
	const double HalfWidthCm = FSLStreetDims::BlockWidthCm / 2.0 + FSLStreetDims::SidewalkWidthCm + FSLStreetDims::RoadWidthCm;

	// Fester Startwert, damit ein Fehler wiederkommt.
	FRandomStream Random(29);
	int32 Place = 0;
	int32 FrameCount = 0;
	int32 NearWallCount = 0;
	int32 InsideCount = 0;
	double UsedSec = 0.0;
	for (int32 Attempt = 0; Attempt < PlaceCount * 20 && Place < PlaceCount; ++Attempt)
	{
		const FVector Location(Random.FRandRange(-HalfLengthCm, HalfLengthCm), Random.FRandRange(-HalfWidthCm, HalfWidthCm), FSLStreetDims::CurbHeightCm + FigureHalfHeightCm + 2.0);
		if (World.OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_Pawn, Body, Params))
		{
			// Hier passt keine Figur hin.
			continue;
		}
		Rig.Figure->SetActorLocation(Location);
		Rig.Camera->PushMode(Modes[Place % UE_ARRAY_COUNT(Modes)], 0.0f);
		Rig.Camera->CutNextFrame();
		const double PitchDeg = Random.FRandRange(-45.0, 25.0);
		const double StartYawDeg = Random.FRandRange(-180.0, 180.0);
		for (int32 Frame = 0; Frame <= FramesPerTurn; ++Frame)
		{
			Rig.Player.GetController()->SetControlRotation(FRotator(PitchDeg, StartYawDeg + Frame * 360.0 / FramesPerTurn, 0.0));
			const double Start = FPlatformTime::Seconds();
			Rig.Step(FrameSec);
			UsedSec += FPlatformTime::Seconds() - Start;

			const FSLCameraView& View = Rig.Camera->GetView();
			const float NearRadiusCm = static_cast<float>(FSLCameraMath::GetNearPlaneRadiusCm(Settings.NearClipCm, View.FovDeg));
			const bool bInside = World.OverlapBlockingTestByChannel(View.Location, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(NearRadiusCm), Params);
			if (bInside && InsideCount < 5)
			{
				AddError(FString::Printf(TEXT("In Geometrie: Figur %s, Kamera %s, %s"), *Location.ToCompactString(), *View.Location.ToCompactString(), *Rig.Camera->GetMode().ToString()));
			}
			InsideCount += bInside ? 1 : 0;
			NearWallCount += Rig.Camera->GetDistanceShare01() < 0.99 ? 1 : 0;
			++FrameCount;
		}
		++Place;
	}
	const double FrameMs = UsedSec * 1000.0 / FMath::Max(FrameCount, 1);
	AddInfo(FString::Printf(TEXT("%d Orte, %d Bilder, davon %d nahe an Waenden und %d in Geometrie, %.3f ms je Bild"), Place, FrameCount, NearWallCount, InsideCount, FrameMs));
	TestEqual(TEXT("Orte"), Place, PlaceCount);
	TestEqual(TEXT("Bilder in Geometrie"), InsideCount, 0);
	// Gegenprobe: Ohne Wände in der Nähe würde der Test nichts beweisen.
	TestTrue(TEXT("In mindestens einem Zehntel der Bilder ist eine Wand im Weg"), NearWallCount * 10 >= FrameCount);
	return !HasAnyErrors();
}

#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLBlendTimeTest, "SL.Render.029.BlendTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLBlendTimeTest::RunTest(const FString& Parameters)
{
	using namespace SLCameraTests;

	const FCameraRig Rig(*this);
	if (!Rig.IsReady())
	{
		return false;
	}

	/** Wechselt den Modus und misst, wann sich das Bild nicht mehr ändert. */
	const auto Measure = [&Rig](const FGameplayTag& Mode, float BlendSec, double& OutFirstStepCm, double& OutMaxStepCm, double& OutLengthCm)
	{
		TArray<FSLCameraView> Views = { Rig.Camera->GetView() };
		Rig.Camera->PushMode(Mode, BlendSec);
		// Im ersten Bild nach dem Aufruf beginnt der Übergang.
		Rig.Step(FrameSec);
		// Nur 1 s, denn nach 2 s ohne Eingabe stellt sich die Fahrzeugkamera von selbst zurück.
		for (int32 Frame = 0; Frame < 100; ++Frame)
		{
			Rig.Step(FrameSec);
			Views.Add(Rig.Camera->GetView());
		}
		int32 LastChange = 0;
		OutMaxStepCm = 0.0;
		for (int32 Index = 1; Index < Views.Num(); ++Index)
		{
			OutMaxStepCm = FMath::Max(OutMaxStepCm, FVector::Dist(Views[Index - 1].Location, Views[Index].Location));
			LastChange = IsSameView(Views[Index], Views.Last()) ? LastChange : Index;
		}
		OutFirstStepCm = FVector::Dist(Views[0].Location, Views[1].Location);
		OutLengthCm = FVector::Dist(Views[0].Location, Views.Last().Location);
		return (LastChange + 1) * FrameSec;
	};

	double FirstStepCm = 0.0;
	double MaxStepCm = 0.0;
	double LengthCm = 0.0;
	const double Seconds = Measure(SLTags::Camera_Vehicle, 0.6f, FirstStepCm, MaxStepCm, LengthCm);
	AddInfo(FString::Printf(TEXT("OnFoot zu Vehicle: %.2f s fuer %.0f cm, erster Schritt %.2f cm, groesster %.2f cm"), Seconds, LengthCm, FirstStepCm, MaxStepCm));
	TestTrue(TEXT("0,60 s, hoechstens 5 % daneben"), FMath::Abs(Seconds - 0.6) <= 0.03);
	TestTrue(TEXT("Die Kamera faehrt wirklich zurueck"), LengthCm > 250.0);
	// Ein gleichmäßiger Übergang hätte 1/60 des Wegs je Bild. Weich heißt: langsam los und in der Mitte höchstens doppelt so schnell.
	TestTrue(TEXT("Beginnt ohne Ruck"), FirstStepCm < LengthCm / 60.0 * 0.25);
	TestTrue(TEXT("Kein Sprung unterwegs"), MaxStepCm < LengthCm / 60.0 * 2.0);

	TestTrue(TEXT("Zu lange Zeiten werden auf 0,60 s gekuerzt"), FMath::Abs(Measure(SLTags::Camera_Aim, 5.0f, FirstStepCm, MaxStepCm, LengthCm) - 0.6) <= 0.03);
	TestTrue(TEXT("Zu kurze Zeiten werden auf 0,25 s angehoben"), FMath::Abs(Measure(SLTags::Camera_OnFoot, 0.01f, FirstStepCm, MaxStepCm, LengthCm) - 0.25) <= 0.02);

	// Wechsel mitten im Wechsel: Das Tempo der Kamera darf nicht springen.
	Rig.Camera->PushMode(SLTags::Camera_Vehicle, 0.6f);
	double LastStepCm = 0.0;
	double MaxChangeCm = 0.0;
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		if (Frame == 25)
		{
			Rig.Camera->PopMode(SLTags::Camera_Vehicle);
		}
		const FVector Before = Rig.Camera->GetView().Location;
		Rig.Step(FrameSec);
		const double StepCm = FVector::Dist(Before, Rig.Camera->GetView().Location);
		MaxChangeCm = FMath::Max(MaxChangeCm, FMath::Abs(StepCm - LastStepCm));
		LastStepCm = StepCm;
	}
	AddInfo(FString::Printf(TEXT("Umkehr auf halbem Weg: Schritt aendert sich um hoechstens %.2f cm je Bild"), MaxChangeCm));
	TestTrue(TEXT("Umkehr ohne Ruck"), MaxChangeCm < 1.5);

	// Blick in einem Bild über die Grenze bei 180 Grad: kürzester Weg und höchstens 720 Grad je Sekunde.
	Rig.Player.GetController()->SetControlRotation(FRotator(0.0, 170.0, 0.0));
	Rig.Step(1.0);
	Rig.Player.GetController()->SetControlRotation(FRotator(0.0, -100.0, 0.0));
	double MaxTurnDeg = 0.0;
	double TurnedDeg = 0.0;
	for (int32 Frame = 0; Frame < 50; ++Frame)
	{
		const double BeforeDeg = Rig.Camera->GetView().Rotation.Yaw;
		Rig.Step(FrameSec);
		const double TurnDeg = FMath::FindDeltaAngleDegrees(BeforeDeg, Rig.Camera->GetView().Rotation.Yaw);
		MaxTurnDeg = FMath::Max(MaxTurnDeg, FMath::Abs(TurnDeg));
		TurnedDeg += TurnDeg;
	}
	TestTrue(TEXT("Hoechstens 720 Grad je Sekunde"), MaxTurnDeg <= 720.0 * FrameSec + 0.01);
	TestTrue(TEXT("90 Grad ueber die 180-Grad-Grenze statt 270 Grad zurueck"), FMath::IsNearlyEqual(TurnedDeg, 90.0, 0.1));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLFovSpeedTest, "SL.Render.029.FovSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLFovSpeedTest::RunTest(const FString& Parameters)
{
	using namespace SLCameraTests;

	constexpr double CmPerSecPerKmh = 1.0 / 0.036;
	FCameraRig Rig(*this);
	if (!Rig.IsReady())
	{
		return false;
	}
	TestTrue(TEXT("Zu Fuss 75 Grad"), FMath::IsNearlyEqual(Rig.Camera->GetView().FovDeg, 75.0f, 0.01f));
	Rig.Camera->PushMode(SLTags::Camera_Vehicle, 0.6f);

	struct FCase
	{
		double SpeedKmh;
		double ExpectedDeg;
	};
	for (const FCase& Case : { FCase{ 0.0, 80.0 }, FCase{ 100.0, 87.5 }, FCase{ 200.0, 95.0 }, FCase{ 300.0, 95.0 } })
	{
		Rig.SetVelocity(FVector(Case.SpeedKmh * CmPerSecPerKmh, 0.0, 0.0));
		Rig.Step(4.0);
		const double FovDeg = Rig.Camera->GetView().FovDeg;
		TestTrue(FString::Printf(TEXT("%.0f km/h: %.2f Grad, erwartet %.1f"), Case.SpeedKmh, FovDeg, Case.ExpectedDeg), FMath::Abs(FovDeg - Case.ExpectedDeg) <= 0.05);
	}

	// Kreisfahrt nach rechts mit 72 km/h und einem Radius von 40 m, also 10 m/s2 quer
	constexpr double SpeedCmPerSec = 2000.0;
	constexpr double TurnDegPerSec = 28.65;
	double MaxRollDeg = 0.0;
	double YawDeg = 0.0;
	for (int32 Frame = 0; Frame < 400; ++Frame)
	{
		YawDeg += TurnDegPerSec * FrameSec;
		Rig.Figure->SetActorRotation(FRotator(0.0, YawDeg, 0.0));
		Rig.SetVelocity(FRotator(0.0, YawDeg, 0.0).Vector() * SpeedCmPerSec);
		Rig.Step(FrameSec);
		MaxRollDeg = FMath::Max(MaxRollDeg, FMath::Abs(Rig.Camera->GetView().Rotation.Roll));
	}
	const double RollDeg = Rig.Camera->GetView().Rotation.Roll;
	const double BehindDeg = FMath::FindDeltaAngleDegrees(Rig.Camera->GetView().Rotation.Yaw, YawDeg);
	AddInfo(FString::Printf(TEXT("Rechtskurve: %.2f Grad Neigung, Kamera %.1f Grad hinter dem Auto"), RollDeg, BehindDeg));
	TestTrue(TEXT("Neigt sich in die Kurve, hoechstens 3 Grad"), RollDeg > 2.5 && MaxRollDeg <= 3.001);
	// In einer gleichmäßigen Kurve ist der Nachlauf genau der Winkel, den das Auto in 0,35 s dreht.
	TestTrue(TEXT("0,35 s Nachlauf"), FMath::Abs(BehindDeg - TurnDegPerSec * 0.35) <= 0.5);

	// Umsehen im stehenden Auto: Die Kamera wartet 2 s und schwenkt dann hinter das Auto.
	Rig.SetVelocity(FVector::ZeroVector);
	Rig.Step(4.0);
	const auto GetSideDeg = [&Rig, YawDeg]() { return FMath::FindDeltaAngleDegrees(YawDeg, Rig.Camera->GetView().Rotation.Yaw); };
	TestTrue(TEXT("Steht hinter dem Auto"), FMath::Abs(GetSideDeg()) <= 0.5);
	for (int32 Frame = 0; Frame < 10; ++Frame)
	{
		// 90 Zähler der Maus nach rechts
		Rig.Player.InjectAxis(SLInputTags::Look, FVector2D(90.0, 0.0));
		Rig.Player.Step();
		Rig.Player.GetController()->UpdateRotation(FrameSec);
		Rig.Step(FrameSec);
	}
	const double LookedDeg = 10 * 90.0 * ASLPlayerCameraManager::LoadSettings().MouseStepDeg;
	TestTrue(FString::Printf(TEXT("Maus nach rechts dreht nach rechts: %.1f Grad"), GetSideDeg()), FMath::IsNearlyEqual(GetSideDeg(), LookedDeg, 0.5));
	Rig.Step(1.8);
	TestTrue(TEXT("Nach 1,8 s noch unveraendert"), FMath::IsNearlyEqual(GetSideDeg(), LookedDeg, 0.5));
	Rig.Step(1.7);
	TestTrue(FString::Printf(TEXT("Nach 3,5 s zurueck hinter dem Auto: %.1f Grad"), GetSideDeg()), FMath::Abs(GetSideDeg()) <= LookedDeg * 0.05);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStackOrderTest, "SL.Render.029.StackOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLStackOrderTest::RunTest(const FString& Parameters)
{
	using namespace SLCameraTests;

	const FCameraRig Rig(*this);
	if (!Rig.IsReady())
	{
		return false;
	}
	ISLCameraDirector* const Director = USLServices::Find<ISLCameraDirector>(Rig.Camera);
	TestTrue(TEXT("Die Kamera ist als ISLCameraDirector angemeldet"), Director == static_cast<ISLCameraDirector*>(Rig.Camera));

	const auto Expect = [this, &Rig](const TCHAR* Step, const FGameplayTag& Mode, double DistanceCm)
	{
		Rig.Step(1.0);
		TestTrue(FString::Printf(TEXT("%s: %s in %.1f cm"), Step, *Rig.Camera->GetMode().ToString(), Rig.GetDistanceCm()),
			Rig.Camera->GetMode() == Mode && FMath::IsNearlyEqual(Rig.GetDistanceCm(), DistanceCm, 0.5));
	};
	Expect(TEXT("Leerer Stapel"), SLTags::Camera_OnFoot, 320.0);
	const FSLCameraView OnFoot = Rig.Camera->GetView();

	Director->PushMode(SLTags::Camera_Aim, 0.3f);
	Expect(TEXT("Aim ueber OnFoot"), SLTags::Camera_Aim, 140.0);
	Director->PopMode(SLTags::Camera_Aim);
	Expect(TEXT("Aim entfernt"), SLTags::Camera_OnFoot, 320.0);
	TestTrue(TEXT("Genau dasselbe Bild wie vorher"), IsSameView(OnFoot, Rig.Camera->GetView()));

	// Doppelt aufgelegt und einmal entfernt ist weg, sonst bliebe die Kamera in Aim hängen.
	Director->PushMode(SLTags::Camera_Aim, 0.3f);
	Director->PushMode(SLTags::Camera_Aim, 0.3f);
	Director->PopMode(SLTags::Camera_Aim);
	Expect(TEXT("Doppeltes Aim"), SLTags::Camera_OnFoot, 320.0);
	Director->PopMode(SLTags::Camera_Interior);
	Expect(TEXT("Modus entfernt, der nie auflag"), SLTags::Camera_OnFoot, 320.0);

	// Verdeckten Modus entfernen
	Director->PushMode(SLTags::Camera_Interior, 0.3f);
	Director->PushMode(SLTags::Camera_Aim, 0.3f);
	Director->PopMode(SLTags::Camera_Interior);
	Expect(TEXT("Interior unter Aim entfernt"), SLTags::Camera_Aim, 140.0);
	Director->PopMode(SLTags::Camera_Aim);
	Expect(TEXT("Stapel wieder leer"), SLTags::Camera_OnFoot, 320.0);

	// Ereignisse der Module 050 und 040
	USLEventBus& Bus = *USLEventBus::Get(Rig.Camera);
	FSLVehiclePayload Vehicle;
	Vehicle.Vehicle = Rig.Figure;
	Bus.BroadcastStruct(SLTags::Event_Vehicle_Entered, Vehicle);
	Expect(TEXT("Eingestiegen"), SLTags::Camera_Vehicle, 650.0);
	Bus.BroadcastStruct(SLTags::Event_Vehicle_Exited, Vehicle);
	Expect(TEXT("Ausgestiegen"), SLTags::Camera_OnFoot, 320.0);
	Director->PushMode(SLTags::Camera_Aim, 0.3f);
	Rig.Step(1.0);
	Bus.BroadcastStruct(SLTags::Event_Character_Switched, FSLCharacterPayload());
	Rig.Step(FrameSec);
	TestTrue(TEXT("Neue Figur: sofort OnFoot, ohne Uebergang"), Rig.Camera->GetMode() == SLTags::Camera_OnFoot && Rig.Camera->GetBlendWeight01() >= 1.0);

	// Filmmodus: Die Kamera bleibt stehen, auch wenn die Figur weiterläuft.
	const FSLCameraView Before = Rig.Camera->GetView();
	Director->PushMode(SLTags::Camera_Cinematic, 0.3f);
	for (int32 Frame = 0; Frame < 50; ++Frame)
	{
		Rig.Figure->AddActorWorldOffset(FVector(5.0, 0.0, 0.0));
		Rig.Step(FrameSec);
	}
	TestTrue(TEXT("Cinematic steht still"), IsSameView(Before, Rig.Camera->GetView()));
	Director->PopMode(SLTags::Camera_Cinematic);
	Expect(TEXT("Nach der Filmszene"), SLTags::Camera_OnFoot, 320.0);
	return !HasAnyErrors();
}

#endif
