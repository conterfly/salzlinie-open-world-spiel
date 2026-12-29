// Tests für Modul 034 (Motion Matching). Start über Tools/Test.ps1 -Filter SL.Character.034
// Gemessen wird die Figur aus dem Code mit CHT_Locomotion, gesteuert über Enhanced Input. Messwerte landen in Saved/Messwerte/034_Motion-Matching.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "SLCharacter.h"
#include "SLCharacterMovement.h"
#include "SLCharacterTestRig.h"
#include "SLLocomotionStyleDef.h"
#include "SLMeasure.h"
#include "SLMeasureLog.h"
#include "SLMotionChooser.h"
#include "SLMotionClips.h"
#include "SLMotionComponent.h"
#include "SLMotionPlayer.h"
#include "SLPlaceholderBody.h"
#include "SLTestConditions.h"

namespace SLMotionTests
{
	constexpr double FrameSec = FSLCharacterTestRig::FrameSec;
	constexpr double WalkStick01 = FSLCharacterTestRig::WalkStick01;
	constexpr double JogStick01 = FSLCharacterTestRig::JogStick01;

	const TCHAR* const LogFolder = TEXT("034_Motion-Matching");

	/** Platz genug für eine Minute Sprint in jede Richtung */
	constexpr double FieldHalfCm = 50000.0;

	bool SpawnOnField(FAutomationTestBase& Test, FSLCharacterTestRig& Rig)
	{
		Rig.AddGround(-FieldHalfCm, 0.0, FieldHalfCm, 0.0, TEXT("Asphalt"), FieldHalfCm);
		return Rig.SpawnWithMotion(Test, FVector::ZeroVector);
	}

	const FSLMotionPlayer& GetPlayer(const FSLCharacterTestRig& Rig)
	{
		return *Rig.GetBody().GetPlayer();
	}

	/** Zufälliger Spieler: wechselt alle 1 bis 3 s Richtung und Gangart und bleibt manchmal stehen. */
	class FRandomRun
	{
	public:
		FRandomRun() : Random(FSLTestConditions::RandomSeed) {}

		void MoveFrame(FSLCharacterTestRig& Rig)
		{
			RestSec -= FrameSec;
			if (RestSec <= 0.0)
			{
				RestSec = Random.FRandRange(1.0f, 3.0f);
				const int32 Gait = Random.RandRange(0, 2);
				const double Size01 = Random.FRand() < 0.2f ? 0.0 : Gait == 0 ? WalkStick01 : JogStick01;
				const double Angle = Random.FRandRange(0.0f, UE_TWO_PI);
				Stick = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Size01;
				Rig.SetSprint(Gait == 2);
			}
			Rig.MoveFrame(Stick);
		}

	private:
		FRandomStream Random;
		FVector2D Stick = FVector2D::ZeroVector;
		double RestSec = 0.0;
	};

	/** Größter Winkel zwischen denselben Gelenken zweier Haltungen in Grad. */
	double GetMaxAngleDeg(const FSLMotionPose& A, const FSLMotionPose& B)
	{
		double MaxRad = 0.0;
		for (int32 Joint = 0; Joint < FSLMotionPose::JointCount; ++Joint)
		{
			MaxRad = FMath::Max(MaxRad, A.Local[Joint].AngularDistance(B.Local[Joint]));
		}
		return FMath::RadiansToDegrees(MaxRad);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLMotionFootSlideTest, "SL.Character.034.FootSlide",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLMotionFootSlideTest::RunTest(const FString& Parameters)
{
	using namespace SLMotionTests;

	constexpr double RunSec = 60.0;
	constexpr double MaxSlideCm = 2.0;

	FSLCharacterTestRig Rig;
	if (!SpawnOnField(*this, Rig))
	{
		return false;
	}
	FRandomRun Run;
	const USLPlaceholderBody& Body = Rig.GetBody();
	TArray<double> SlidesCm;
	FVector PlantedAt[FSLMotionSkeleton::SideCount];
	double SlideCm[FSLMotionSkeleton::SideCount] = { 0.0, 0.0 };
	bool bWasPlanted[FSLMotionSkeleton::SideCount] = { false, false };
	for (int32 Frame = FMath::RoundToInt32(RunSec / FrameSec); Frame > 0; --Frame)
	{
		Run.MoveFrame(Rig);
		for (int32 Foot = 0; Foot < FSLMotionSkeleton::SideCount; ++Foot)
		{
			const bool bPlanted = Body.IsPlanted(Foot);
			const FVector& Sole = Body.GetSoleLocation(Foot);
			if (bPlanted && !bWasPlanted[Foot])
			{
				PlantedAt[Foot] = Sole;
				SlideCm[Foot] = 0.0;
			}
			if (bPlanted)
			{
				SlideCm[Foot] = FMath::Max(SlideCm[Foot], FVector::Dist2D(Sole, PlantedAt[Foot]));
			}
			else if (bWasPlanted[Foot])
			{
				SlidesCm.Add(SlideCm[Foot]);
			}
			bWasPlanted[Foot] = bPlanted;
		}
	}

	FSLMeasureLog Log(*this, LogFolder, TEXT("FootSlide"));
	Log.AddRange(TEXT("Schritte"), SlidesCm.Num(), TEXT(""), 60.0, 400.0);
	if (SlidesCm.IsEmpty())
	{
		return false;
	}
	SlidesCm.Sort();
	Log.AddRange(TEXT("Rutschen in 95 % der Schritte"), SlidesCm[(SlidesCm.Num() - 1) * 95 / 100], TEXT("cm"), 0.0, MaxSlideCm);
	AddInfo(FString::Printf(TEXT("Groesstes Rutschen %.2f cm, %d Wechsel der Aufnahme, %d Suchen"),
		SlidesCm.Last(), GetPlayer(Rig).GetJumpCount(), GetPlayer(Rig).GetSearchCount()));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLMotionTurnResponseTest, "SL.Character.034.TurnResponse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLMotionTurnResponseTest::RunTest(const FString& Parameters)
{
	using namespace SLMotionTests;

	constexpr int32 TurnCount = 20;
	constexpr double MaxResponseSec = 0.15;
	constexpr double MaxWaitSec = 1.0;

	FSLCharacterTestRig Rig;
	if (!SpawnOnField(*this, Rig))
	{
		return false;
	}
	double Stick01 = JogStick01;
	double WorstPickSec = 0.0;
	double WorstFootSec = 0.0;
	for (int32 Turn = 0; Turn < TurnCount; ++Turn)
	{
		// Jedes Mal an einer anderen Stelle im Schritt
		Rig.Move(Stick01, 1.5 + Turn * 0.037);
		Stick01 = -Stick01;
		const FSLMotionPlayer& Player = GetPlayer(Rig);
		const int32 JumpsBefore = Player.GetJumpCount();
		const bool bPlantedBefore[FSLMotionSkeleton::SideCount] = { Player.GetResult().Feet[0].bPlanted, Player.GetResult().Feet[1].bPlanted };
		double PickSec = MaxWaitSec;
		double FootSec = MaxWaitSec;
		for (double Seconds = FrameSec; Seconds < MaxWaitSec && (PickSec == MaxWaitSec || FootSec == MaxWaitSec); Seconds += FrameSec)
		{
			Rig.MoveFrame(Stick01);
			if (PickSec == MaxWaitSec && Player.GetState() == ESLMotionState::RunTurn && Player.GetJumpCount() > JumpsBefore)
			{
				PickSec = Seconds;
			}
			const auto& Feet = Player.GetResult().Feet;
			if (FootSec == MaxWaitSec && (Feet[0].bPlanted != bPlantedBefore[0] || Feet[1].bPlanted != bPlantedBefore[1]))
			{
				FootSec = Seconds;
			}
		}
		WorstPickSec = FMath::Max(WorstPickSec, PickSec);
		WorstFootSec = FMath::Max(WorstFootSec, FootSec);
	}

	FSLMeasureLog Log(*this, LogFolder, TEXT("TurnResponse"));
	Log.AddRange(TEXT("Laengste Zeit bis zur Aufnahme mit Drehung"), WorstPickSec, TEXT("s"), 0.0, MaxResponseSec);
	Log.AddRange(TEXT("Laengste Zeit, bis ein Fuss umsetzt"), WorstFootSec, TEXT("s"), 0.0, MaxResponseSec);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLMotionSearchCostTest, "SL.Character.034.SearchCost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLMotionSearchCostTest::RunTest(const FString& Parameters)
{
	using namespace SLMotionTests;

	constexpr int32 FigureCount = 26;
	constexpr double RunSec = 10.0;
	constexpr double MaxFrameMs = 1.2;
	constexpr double MaxFigureSearchMs = 0.05;

	FSLCharacterTestRig Rig;
	if (!SpawnOnField(*this, Rig))
	{
		return false;
	}

	// Einen echten Lauf aufzeichnen und alle Figuren zeitversetzt damit laufen lassen
	USLMotionComponent& Motion = *Rig.GetCharacter().GetMotion();
	FRandomRun Run;
	TArray<FSLMotionInput> Inputs;
	Inputs.SetNum(FMath::RoundToInt32(RunSec / FrameSec));
	for (FSLMotionInput& Input : Inputs)
	{
		Run.MoveFrame(Rig);
		Motion.MakeInput(0.0, 1.0, Input);
		Input.DeltaTime = FrameSec;
	}

	TArray<FSLMotionPlayer> Players;
	Players.SetNum(FigureCount);
	const TArray<TObjectPtr<const USLLocomotionStyleDef>>& Styles = Motion.GetMotion()->Styles;
	const FSLMeasure Cost = FSLMeasure::Repeat([&Inputs, &Players, &Styles]()
	{
		const double StartSec = FPlatformTime::Seconds();
		for (int32 Frame = 0; Frame < Inputs.Num(); ++Frame)
		{
			for (int32 Index = 0; Index < Players.Num(); ++Index)
			{
				FSLMotionInput Input = Inputs[(Frame + Index * 37) % Inputs.Num()];
				Input.Style = Styles[Index % Styles.Num()];
				Players[Index].Advance(Input);
			}
		}
		return (FPlatformTime::Seconds() - StartSec) * 1000.0 / Inputs.Num();
	});
	Cost.Check(*this, TEXT("26 Figuren je Frame"), TEXT("ms"), MaxFrameMs);

	int32 SearchCount = 0;
	for (const FSLMotionPlayer& Player : Players)
	{
		SearchCount += Player.GetSearchCount();
	}
	// Auch wenn die ganze Zeit nur Suchen waere, darf eine nicht teurer sein.
	const double Frames = static_cast<double>(Inputs.Num()) * (FSLMeasure::DefaultRunCount + 1);
	const double SearchMs = SearchCount > 0 ? Cost.Mean * Frames / SearchCount : 0.0;
	FSLMeasureLog Log(*this, LogFolder, TEXT("SearchCost"));
	Log.AddRange(TEXT("26 Figuren je Frame"), Cost.Mean, TEXT("ms"), 0.0, MaxFrameMs);
	Log.AddRange(TEXT("Hoechstens je Suche"), SearchMs, TEXT("ms"), 0.0, MaxFigureSearchMs);
	Log.AddRange(TEXT("Suchen je Figur und Sekunde"), SearchCount / (Frames * FrameSec * FigureCount), TEXT(""), 1.0, 12.0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLMotionStyleSwitchTest, "SL.Character.034.StyleSwitch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLMotionStyleSwitchTest::RunTest(const FString& Parameters)
{
	using namespace SLMotionTests;

	constexpr int32 SwitchCount = 20;
	constexpr double SwitchSec = 0.4;

	/** Schneller dreht sich im normalen Gehen kein Gelenk. Ein Sprung in einem Bild wären mehrere tausend. */
	constexpr double MaxJointDegPerSec = 1500.0;
	constexpr double MaxRestDeg = 10.0;

	FSLCharacterTestRig Rig;
	if (!SpawnOnField(*this, Rig))
	{
		return false;
	}
	USLMotionComponent& Motion = *Rig.GetCharacter().GetMotion();
	const USLMotionClips& Clips = *Motion.GetMotion()->Clips;
	const FName Injured(TEXT("Injured"));
	double WorstPickSec = 0.0;
	double WorstJointDegPerSec = 0.0;
	double WorstRestDeg = 0.0;
	int32 RestCount = 0;
	for (int32 Switch = 0; Switch < SwitchCount; ++Switch)
	{
		Motion.SetStyle(TEXT("Neutral"));
		Rig.Move(WalkStick01, 2.0 + Switch * 0.043);
		Motion.SetStyle(Injured);

		const FSLMotionPlayer& Player = GetPlayer(Rig);
		FSLMotionPose Last = Player.GetResult().Pose;
		double PickSec = SwitchSec;
		int32 PickJump = 0;
		for (double Seconds = FrameSec; Seconds <= SwitchSec; Seconds += FrameSec)
		{
			Rig.MoveFrame(WalkStick01);
			const FSLMotionPose& Pose = Player.GetResult().Pose;
			WorstJointDegPerSec = FMath::Max(WorstJointDegPerSec, GetMaxAngleDeg(Last, Pose) / FrameSec);
			Last = Pose;
			if (PickSec == SwitchSec && Clips.Clips[Player.GetPlace().Clip].Style == Injured)
			{
				PickSec = Seconds;
				PickJump = Player.GetJumpCount();
			}
		}
		WorstPickSec = FMath::Max(WorstPickSec, PickSec);
		if (Player.GetJumpCount() == PickJump)
		{
			// Was jetzt noch zur Aufnahme fehlt, ist der Rest des Übergangs. Nach einem weiteren Wechsel wäre es dessen Anfang.
			FSLMotionPose Recorded;
			Clips.GetPose(Player.GetPlace(), Recorded);
			WorstRestDeg = FMath::Max(WorstRestDeg, GetMaxAngleDeg(Recorded, Last));
			++RestCount;
		}
	}

	FSLMeasureLog Log(*this, LogFolder, TEXT("StyleSwitch"));
	Log.AddRange(TEXT("Laengste Zeit bis zur Aufnahme Injured"), WorstPickSec, TEXT("s"), 0.0, 0.15);
	Log.AddRange(TEXT("Schnellstes Gelenk im Uebergang"), WorstJointDegPerSec, TEXT("Grad/s"), 1.0, MaxJointDegPerSec);
	Log.AddRange(TEXT("Uebergaenge ohne weiteren Wechsel"), RestCount, TEXT(""), 5.0, SwitchCount);
	Log.AddRange(TEXT("Rest des Uebergangs nach 0,4 s"), WorstRestDeg, TEXT("Grad"), 0.0, MaxRestDeg);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLMotionSpeedKeptTest, "SL.Character.034.SpeedKept",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLMotionSpeedKeptTest::RunTest(const FString& Parameters)
{
	using namespace SLMotionTests;

	struct FCase
	{
		const TCHAR* Name;
		double Stick01;
		bool bSprint;
		double ExpectedMps;
		ESLGait Gait;
	};
	const FCase Cases[] = {
		{ TEXT("Gehen"), WalkStick01, false, 1.4, ESLGait::Walk },
		{ TEXT("Joggen"), JogStick01, false, 3.5, ESLGait::Jog },
		{ TEXT("Sprint"), JogStick01, true, 6.5, ESLGait::Sprint },
	};

	FSLCharacterTestRig Rig;
	if (!SpawnOnField(*this, Rig))
	{
		return false;
	}
	FSLMeasureLog Log(*this, LogFolder, TEXT("SpeedKept"));
	USLMotionComponent& Motion = *Rig.GetCharacter().GetMotion();
	double Direction = 1.0;
	for (const USLLocomotionStyleDef* const Style : Motion.GetMotion()->Styles)
	{
		Motion.SetStyle(Style->Id);
		for (const FCase& Case : Cases)
		{
			// Hin und her, damit das Feld reicht
			Direction = -Direction;
			Rig.SetSprint(Case.bSprint);
			Rig.Move(Direction * Case.Stick01, 2.0);
			const double SpeedMps = Rig.MeasureSpeed(Direction * Case.Stick01, 1000.0) / 100.0;
			Log.AddTarget(FString::Printf(TEXT("%s, %s"), *Style->ClipStyle.ToString(), Case.Name), SpeedMps, TEXT("m/s"),
				Case.ExpectedMps * Style->GetSpeedFactor(Case.Gait));
			Rig.SetSprint(false);
		}
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLMotionMemorySizeTest, "SL.Character.034.MemorySize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLMotionMemorySizeTest::RunTest(const FString& Parameters)
{
	using namespace SLMotionTests;

	constexpr int32 SpecStyleCount = 6;

	FSLCharacterTestRig Rig;
	if (!SpawnOnField(*this, Rig))
	{
		return false;
	}
	const USLMotionChooser& Motion = *Rig.GetCharacter().GetMotion()->GetMotion();
	FSLMeasureLog Log(*this, LogFolder, TEXT("MemorySize"));
	Log.AddRange(TEXT("Aufnahmen und Datenbanken"), Motion.GetSizeBytes() / 1.0e6, TEXT("MB"), 1.0, 400.0);
	Log.AddRange(TEXT("Laenge der Aufnahmen"), Motion.Clips->GetFrameCount() / USLMotionClips::Fps / 60.0, TEXT("min"), 45.0, 120.0);
	Log.AddRange(TEXT("Gangarten"), Motion.Styles.Num(), TEXT(""), SpecStyleCount, 50.0);
	for (const USLLocomotionStyleDef* const Style : Motion.Styles)
	{
		// Jede Gangart braucht eigene Aufnahmen zum Gehen, der Rest darf von Neutral kommen.
		const USLMotionChooser::FResult Choice = Motion.Choose(ESLMotionState::Walk, Style->ClipStyle, FGameplayTag());
		TestTrue(FString::Printf(TEXT("%s hat eigene Aufnahmen"), *Style->Id.ToString()), !Choice.Databases.IsEmpty() && Choice.ClipStyle == Style->ClipStyle);
	}
	return !HasAnyErrors();
}

#endif
