// Tests für Modul 031 (Laufen). Start über Tools/Test.ps1 -Filter SL.Character.031
// Gemessen wird die Figur aus dem Code, gesteuert über Enhanced Input. Der Körper ist die Gliederpuppe.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Input/SLInputTags.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLCharacter.h"
#include "SLCharacterMovement.h"
#include "SLMovementSettings.h"
#include "SLPlaceholderBody.h"
#include "SLPlayerController.h"
#include "SLSurfaceSubsystem.h"
#include "SLTestPlayer.h"

namespace SLCharacterTests
{
	/** So lang ist ein Frame von FSLTestPlayer. */
	constexpr float FrameSec = 0.01f;

	/** Erlaubte Abweichung aller Messwerte (Modul 031, Tests) */
	constexpr double Tolerance01 = 0.05;

	constexpr double BoxHalfWidthCm = 500.0;
	constexpr double BoxHalfHeightCm = 50.0;

	/** Ausschlag des Sticks je Gangart */
	constexpr double WalkStick01 = 0.4;
	constexpr double JogStick01 = 1.0;

	/** Physical Material aus Modul 009, z. B. für Sand. nullptr, wenn es fehlt. */
	UPhysicalMaterial* LoadSurface(const TCHAR* Name)
	{
		const FString PackageName = FString(TEXT("/Game/SL/World/009_Terrain/PM_")) + Name;
		return FPackageName::DoesPackageExist(PackageName) ? LoadObject<UPhysicalMaterial>(nullptr, *(PackageName + TEXT(".PM_") + Name)) : nullptr;
	}

	/** Kleine Welt mit Spieler. Erst Boden anlegen, dann Spawn. */
	class FCharacterRig
	{
	public:
		FCharacterRig()
		{
			// Im Spiel meldet sich die Abfrage des Untergrunds beim Start der Karte an.
			if (USLSurfaceSubsystem* const Surfaces = GetWorld().GetSubsystem<USLSurfaceSubsystem>())
			{
				Surfaces->OnWorldBeginPlay(GetWorld());
			}
		}

		/** Quader mit der Oberkante von FromX bis ToX. Verschiedene Höhen ergeben eine Rampe. */
		void AddGround(double FromX, double FromZ, double ToX, double ToZ, const TCHAR* Surface = TEXT("Asphalt")) const
		{
			const FVector From(FromX, 0.0, FromZ);
			const FVector Way = FVector(ToX, 0.0, ToZ) - From;
			const FRotator Rotation = Way.Rotation();
			AActor* const Actor = GetWorld().SpawnActor<AActor>();
			UBoxComponent* const Box = NewObject<UBoxComponent>(Actor);
			Box->SetBoxExtent(FVector(Way.Size() / 2.0, BoxHalfWidthCm, BoxHalfHeightCm));
			Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Box->SetPhysMaterialOverride(LoadSurface(Surface));
			Box->SetWorldLocation(From + Way / 2.0 - Rotation.RotateVector(FVector::UpVector) * BoxHalfHeightCm);
			Box->SetWorldRotation(Rotation);
			Actor->SetRootComponent(Box);
			Box->RegisterComponent();
		}

		/** Stellt die Figur auf den Boden. Sie schaut nach +X. false mit Testfehler, wenn etwas fehlt. */
		bool Spawn(FAutomationTestBase& Test, const FVector& Ground)
		{
			Character = GetWorld().SpawnActor<ASLCharacter>(Ground + FVector(0.0, 0.0, 95.0), FRotator::ZeroRotator);
			if (!Test.TestNotNull(TEXT("Figur"), Character))
			{
				return false;
			}
			if (Character->GetSettings().HasAnyFlags(RF_ClassDefaultObject))
			{
				Test.AddError(TEXT("DA_Movement_Default fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
				return false;
			}
			Character->DispatchBeginPlay();
			Player.GetController()->Possess(Character);
			Move(0.0, 0.5);
			return Test.TestTrue(TEXT("Figur steht auf dem Boden"), GetMovement().IsMovingOnGround());
		}

		UWorld& GetWorld() const { return *Player.GetController()->GetWorld(); }
		ASLCharacter& GetCharacter() const { return *Character; }
		USLCharacterMovement& GetMovement() const { return *Character->GetSLMovement(); }
		const USLPlaceholderBody& GetBody() const { return *Character->GetPlaceholderBody(); }

		FVector GetFeet() const { return GetMovement().GetActorFeetLocation(); }
		double GetSpeed() const { return GetMovement().Velocity.Size2D(); }

		/** Ein Frame. Stick01 zeigt nach vorn, negativ nach hinten. Die Welt tickt nicht von selbst. */
		void MoveFrame(double Stick01)
		{
			if (Stick01 != 0.0)
			{
				Player.InjectAxis(SLInputTags::Move, FVector2D(0.0, Stick01));
			}
			Player.Step();
			GetWorld().TimeSeconds += FrameSec;
			GetMovement().TickComponent(FrameSec, LEVELTICK_All, nullptr);
			Character->GetPlaceholderBody()->TickComponent(FrameSec, LEVELTICK_All, nullptr);
		}

		void Move(double Stick01, double Seconds)
		{
			for (int32 Frame = FMath::RoundToInt32(Seconds / FrameSec); Frame > 0; --Frame)
			{
				MoveFrame(Stick01);
			}
		}

		void SetSprint(bool bOn)
		{
			if (bOn)
			{
				Player.Press(EKeys::LeftShift);
			}
			else
			{
				Player.Release(EKeys::LeftShift);
			}
		}

		void PressJump() { Player.Press(EKeys::SpaceBar); }
		void ReleaseJump() { Player.Release(EKeys::SpaceBar); }

		/** Mittleres Tempo auf der nächsten Strecke in cm/s. */
		double MeasureSpeed(double Stick01, double DistanceCm)
		{
			constexpr int32 MaxFrames = 6000;
			const FVector Start = GetFeet();
			int32 Frames = 0;
			while (FVector::Dist2D(Start, GetFeet()) < DistanceCm && Frames < MaxFrames)
			{
				MoveFrame(Stick01);
				++Frames;
			}
			return FVector::Dist2D(Start, GetFeet()) / (Frames * FrameSec);
		}

	private:
		FSLTestPlayer Player;

		/** Gehört der Testwelt. */
		ASLCharacter* Character = nullptr;
	};

	void TestNear(FAutomationTestBase& Test, const FString& What, double Value, double Expected)
	{
		Test.TestTrue(FString::Printf(TEXT("%s: %.3f, erwartet %.3f"), *What, Value, Expected), FMath::Abs(Value - Expected) <= Expected * Tolerance01);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWalkSpeedTest, "SL.Character.031.WalkSpeeds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWalkSpeedTest::RunTest(const FString& Parameters)
{
	using namespace SLCharacterTests;

	struct FCase
	{
		const TCHAR* Name;
		double Stick01;
		bool bSprint;
		double ExpectedMps;
	};
	const FCase Cases[] = {
		{ TEXT("Gehen"), WalkStick01, false, 1.4 },
		{ TEXT("Joggen"), JogStick01, false, 3.5 },
		{ TEXT("Sprint"), JogStick01, true, 6.5 },
	};
	constexpr int32 RunCount = 10;

	for (const FCase& Case : Cases)
	{
		FCharacterRig Rig;
		Rig.AddGround(-1000.0, 0.0, 30000.0, 0.0);
		if (!Rig.Spawn(*this, FVector::ZeroVector))
		{
			return false;
		}
		double SumMps = 0.0;
		for (int32 Run = 0; Run < RunCount; ++Run)
		{
			Rig.SetSprint(Case.bSprint);
			Rig.Move(Case.Stick01, 1.5);
			const double SpeedMps = Rig.MeasureSpeed(Case.Stick01, 1000.0) / 100.0;
			TestNear(*this, FString::Printf(TEXT("%s, Lauf %d in m/s"), Case.Name, Run + 1), SpeedMps, Case.ExpectedMps);
			SumMps += SpeedMps;
			Rig.SetSprint(false);
			Rig.Move(0.0, 1.0);
		}
		AddInfo(FString::Printf(TEXT("%s: im Mittel %.3f m/s"), Case.Name, SumMps / RunCount));
	}

	FCharacterRig Rig;
	Rig.AddGround(-1000.0, 0.0, 5000.0, 0.0);
	if (!Rig.Spawn(*this, FVector::ZeroVector))
	{
		return false;
	}
	int32 Frames = 0;
	while (Rig.GetSpeed() < 349.0 && Frames < 200)
	{
		Rig.MoveFrame(JogStick01);
		++Frames;
	}
	const double AccelerateSec = Frames * FrameSec;
	AddInfo(FString::Printf(TEXT("Vom Stand zum Joggen: %.2f s"), AccelerateSec));
	TestNear(*this, TEXT("Vom Stand zum Joggen in s"), AccelerateSec, 0.35);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStopDistanceTest, "SL.Character.031.StopDistance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLStopDistanceTest::RunTest(const FString& Parameters)
{
	using namespace SLCharacterTests;

	FCharacterRig Rig;
	Rig.AddGround(-1000.0, 0.0, 5000.0, 0.0);
	if (!Rig.Spawn(*this, FVector::ZeroVector))
	{
		return false;
	}
	Rig.SetSprint(true);
	Rig.Move(JogStick01, 2.0);
	Rig.SetSprint(false);

	const FVector Start = Rig.GetFeet();
	int32 Frames = 0;
	do
	{
		Rig.MoveFrame(0.0);
		++Frames;
	}
	while (Rig.GetSpeed() > 0.0 && Frames < 500);

	const double DistanceM = FVector::Dist2D(Start, Rig.GetFeet()) / 100.0;
	AddInfo(FString::Printf(TEXT("Aus dem Sprint: %.2f m in %.2f s"), DistanceM, Frames * FrameSec));
	TestNear(*this, TEXT("Anhalteweg in m"), DistanceM, 1.8);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLJumpHeightTest, "SL.Character.031.JumpHeight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLJumpHeightTest::RunTest(const FString& Parameters)
{
	using namespace SLCharacterTests;

	FCharacterRig Rig;
	Rig.AddGround(-1000.0, 0.0, 6000.0, 0.0);
	if (!Rig.Spawn(*this, FVector::ZeroVector))
	{
		return false;
	}

	// Höhe und Weite eines Sprungs in m, vom Absprung bis zur Landung
	const auto MeasureJump = [&Rig](double Stick01)
	{
		const FVector Start = Rig.GetFeet();
		double TopCm = Start.Z;
		Rig.PressJump();
		int32 Frames = 0;
		do
		{
			Rig.MoveFrame(Stick01);
			TopCm = FMath::Max(TopCm, Rig.GetFeet().Z);
			++Frames;
		}
		while (Rig.GetMovement().IsFalling() && Frames < 200);
		Rig.ReleaseJump();
		return FVector2D(FVector::Dist2D(Start, Rig.GetFeet()), TopCm - Start.Z) / 100.0;
	};

	constexpr int32 JumpCount = 10;
	double SumM = 0.0;
	for (int32 Index = 0; Index < JumpCount; ++Index)
	{
		const double HeightM = MeasureJump(0.0).Y;
		TestNear(*this, FString::Printf(TEXT("Sprung %d in m"), Index + 1), HeightM, 0.55);
		SumM += HeightM;
		Rig.Move(0.0, 0.3);
	}
	Rig.SetSprint(true);
	Rig.Move(JogStick01, 2.0);
	const double LengthM = MeasureJump(JogStick01).X;
	AddInfo(FString::Printf(TEXT("Hoehe im Mittel %.3f m, Weite aus dem Sprint %.2f m"), SumM / JumpCount, LengthM));
	TestNear(*this, TEXT("Weite aus dem Sprint in m"), LengthM, 4.3);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStairClimbTest, "SL.Character.031.StairClimb",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLStairClimbTest::RunTest(const FString& Parameters)
{
	using namespace SLCharacterTests;

	constexpr int32 StepCount = 20;
	constexpr double StepHeightCm = 18.0;
	constexpr double StepDepthCm = 28.0;
	constexpr double StairStartX = 1000.0;
	constexpr double StairLengthCm = StepCount * StepDepthCm;

	FCharacterRig Rig;
	Rig.AddGround(-1000.0, 0.0, StairStartX, 0.0);
	for (int32 Step = 0; Step < StepCount; ++Step)
	{
		const double Height = (Step + 1) * StepHeightCm;
		Rig.AddGround(StairStartX + Step * StepDepthCm, Height, StairStartX + (Step + 1) * StepDepthCm, Height);
	}
	Rig.AddGround(StairStartX + StairLengthCm, StepCount * StepHeightCm, 5000.0, StepCount * StepHeightCm);
	if (!Rig.Spawn(*this, FVector::ZeroVector))
	{
		return false;
	}

	Rig.Move(JogStick01, 1.0);
	const double FlatSpeed = Rig.MeasureSpeed(JogStick01, 300.0);
	Rig.MeasureSpeed(JogStick01, StairStartX - Rig.GetFeet().X);

	double SlowestSpeed = FlatSpeed;
	const FVector Start = Rig.GetFeet();
	int32 Frames = 0;
	while (Rig.GetFeet().X < StairStartX + StairLengthCm && Frames < 1000)
	{
		Rig.MoveFrame(JogStick01);
		SlowestSpeed = FMath::Min(SlowestSpeed, Rig.GetSpeed());
		++Frames;
	}
	const double StairSpeed = FVector::Dist2D(Start, Rig.GetFeet()) / (Frames * FrameSec);
	const double LossPct = (1.0 - StairSpeed / FlatSpeed) * 100.0;
	AddInfo(FString::Printf(TEXT("Ebene %.2f m/s, Treppe %.2f m/s, also %.1f %% langsamer. Langsamster Moment %.2f m/s"),
		FlatSpeed / 100.0, StairSpeed / 100.0, LossPct, SlowestSpeed / 100.0));
	TestTrue(TEXT("Oben angekommen"), Rig.GetFeet().Z > StepCount * StepHeightCm - 1.0);
	TestTrue(FString::Printf(TEXT("Hoechstens 5 %% langsamer, gemessen %.1f %%"), LossPct), LossPct <= 5.0);
	TestTrue(TEXT("Kein Stopp auf der Treppe"), SlowestSpeed > FlatSpeed / 2.0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLFootGapTest, "SL.Character.031.FootGap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFootGapTest::RunTest(const FString& Parameters)
{
	using namespace SLCharacterTests;

	constexpr double CurbCm = 12.0;
	constexpr double HillCm = 110.0;
	constexpr double MaxGapCm = 1.5;
	constexpr double MaxSlideCm = 3.0;
	constexpr double RouteStartX = 0.0;
	constexpr double RouteEndX = 2700.0;
	constexpr int32 FrameCount = 6000;

	// Straße, Gehweg mit zwei Bordsteinen, Straße, Hang mit 15 Grad hinauf und hinunter
	FCharacterRig Rig;
	Rig.AddGround(-1000.0, 0.0, 4000.0, 0.0);
	Rig.AddGround(500.0, CurbCm, 900.0, CurbCm);
	Rig.AddGround(1200.0, 0.0, 1610.0, HillCm);
	Rig.AddGround(1610.0, HillCm, 1900.0, HillCm);
	Rig.AddGround(1900.0, HillCm, 2310.0, 0.0);
	if (!Rig.Spawn(*this, FVector::ZeroVector))
	{
		return false;
	}

	const USLPlaceholderBody& Body = Rig.GetBody();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLFootGapTest), /*bTraceComplex*/ false, &Rig.GetCharacter());
	FVector PlantedAt[FSLStepCycle::FootCount];
	bool bWasPlanted[FSLStepCycle::FootCount] = { false, false };
	double Direction = 1.0;
	double WorstGapCm = 0.0;
	double WorstSlideCm = 0.0;
	int32 GoodFrames = 0;
	int32 StepCount = 0;
	int32 Lap = 0;
	for (int32 Frame = 0; Frame < FrameCount; ++Frame)
	{
		const double X = Rig.GetFeet().X;
		if ((Direction > 0.0 && X > RouteEndX) || (Direction < 0.0 && X < RouteStartX))
		{
			// Abwechselnd joggen, sprinten und gehen
			Direction = -Direction;
			++Lap;
			Rig.SetSprint(Lap % 3 == 1);
		}
		Rig.MoveFrame(Direction * (Lap % 3 == 2 ? WalkStick01 : JogStick01));

		double FrameGapCm = 0.0;
		for (int32 Foot = 0; Foot < FSLStepCycle::FootCount; ++Foot)
		{
			const FVector Sole = Body.GetSoleLocation(Foot);
			const bool bPlanted = Body.IsPlanted(Foot);
			if (bPlanted && !bWasPlanted[Foot])
			{
				PlantedAt[Foot] = Sole;
				++StepCount;
			}
			bWasPlanted[Foot] = bPlanted;
			if (!bPlanted)
			{
				continue;
			}
			WorstSlideCm = FMath::Max(WorstSlideCm, FVector::Dist2D(Sole, PlantedAt[Foot]));

			FHitResult Hit;
			const FVector Reach(0.0, 0.0, 60.0);
			const bool bHit = Rig.GetWorld().LineTraceSingleByChannel(Hit, Sole + Reach, Sole - Reach, ECC_Pawn, Params);
			FrameGapCm = FMath::Max(FrameGapCm, bHit ? FMath::Abs(Sole.Z - Hit.ImpactPoint.Z) : Reach.Z);
		}
		WorstGapCm = FMath::Max(WorstGapCm, FrameGapCm);
		GoodFrames += FrameGapCm <= MaxGapCm ? 1 : 0;
	}

	const double GoodPct = 100.0 * GoodFrames / FrameCount;
	AddInfo(FString::Printf(TEXT("%.1f %% der Frames bis 1,5 cm, groesster Abstand %.1f cm. %d Schritte, groesstes Rutschen %.1f cm"),
		GoodPct, WorstGapCm, StepCount, WorstSlideCm));
	TestTrue(TEXT("Mindestens 100 Schritte gemessen"), StepCount >= 100);
	TestTrue(FString::Printf(TEXT("Fussabstand bis 1,5 cm in %.1f %% der Frames, noetig sind 98 %%"), GoodPct), GoodPct >= 98.0);
	TestTrue(FString::Printf(TEXT("Fussrutschen %.1f cm, erlaubt sind 3 cm"), WorstSlideCm), WorstSlideCm <= MaxSlideCm);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSandSlowTest, "SL.Character.031.SandSlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLSandSlowTest::RunTest(const FString& Parameters)
{
	using namespace SLCharacterTests;

	if (LoadSurface(TEXT("Sand")) == nullptr)
	{
		AddError(TEXT("PM_Sand fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}

	FCharacterRig Rig;
	Rig.AddGround(-1000.0, 0.0, 5000.0, 0.0, TEXT("Sand"));
	if (!Rig.Spawn(*this, FVector::ZeroVector))
	{
		return false;
	}
	Rig.Move(JogStick01, 1.0);
	const double SpeedMps = Rig.MeasureSpeed(JogStick01, 1000.0) / 100.0;
	AddInfo(FString::Printf(TEXT("Joggen auf Sand: %.3f m/s"), SpeedMps));
	TestNear(*this, TEXT("Joggen auf Sand in m/s"), SpeedMps, 2.8);
	return !HasAnyErrors();
}

#endif
