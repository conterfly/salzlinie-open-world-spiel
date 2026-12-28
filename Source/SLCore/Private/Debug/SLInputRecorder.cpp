#include "Debug/SLInputRecorder.h"

#include "Debug/SLDebugTeleporter.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Save/SLSaveSubsystem.h"
#include "SLLog.h"
#include "SLPlayerController.h"

namespace
{
	void SeedRandom(int32 Seed)
	{
		FMath::RandInit(Seed);
		FMath::SRandInit(Seed);
	}

	/** nullptr, solange der Spieler ein Auto fährt. Dessen Tempo steht schon im Spielstand. */
	UCharacterMovementComponent* FindMovement(const ASLPlayerController& Controller)
	{
		const ACharacter* const Character = Cast<ACharacter>(Controller.GetPawn());
		return Character != nullptr ? Character->GetCharacterMovement() : nullptr;
	}

	bool IsPress(const FSLInputEvent& Event)
	{
		return Event.Event == IE_Pressed || Event.Event == IE_DoubleClick;
	}
}

FSLInputFrame USLInputRecorder::Measure(const ASLPlayerController& Controller)
{
	FSLInputFrame Frame;
	Frame.View = Controller.GetControlRotation();
	if (const AActor* const Mover = FSLDebugTeleporter::FindMover(Controller))
	{
		Frame.Location = Mover->GetActorLocation();
	}
	if (const UCharacterMovementComponent* const Movement = FindMovement(Controller))
	{
		Frame.Velocity = Movement->Velocity;
		Frame.bFalling = Movement->IsFalling();
	}
	return Frame;
}

// ---- Aufnahme ----

void USLInputRecorder::StartRecording(ASLPlayerController& Controller)
{
	StopReplay();
	Owner = &Controller;
	Segments.Reset();
	Arrived.Reset();
	Held.Reset();
	bRecording = true;
}

void USLInputRecorder::StopRecording()
{
	bRecording = false;
	Arrived.Reset();
}

bool USLInputRecorder::HandleInput(const FInputKeyEventArgs& Args)
{
	if (bReplaying)
	{
		return bSending;
	}
	if (bRecording)
	{
		FSLInputEvent& Event = Arrived.AddDefaulted_GetRef();
		Event.Key = Args.Key.GetFName();
		Event.Event = static_cast<uint8>(Args.Event);
		Event.Amount = Args.AmountDepressed;
		Event.SampleCount = Args.NumSamples;
	}
	return true;
}

void USLInputRecorder::BeginFrame(ASLPlayerController& Controller, double DeltaSec)
{
	if (&Controller != Owner.Get() || Controller.GetWorld()->IsPaused())
	{
		return;
	}
	if (bReplaying)
	{
		ReplayFrame(Controller);
	}
	else if (bRecording)
	{
		RecordFrame(Controller, DeltaSec);
	}
}

void USLInputRecorder::RecordFrame(ASLPlayerController& Controller, double DeltaSec)
{
	if (NeedsSegment(Controller))
	{
		BeginSegment(Controller);
	}
	FSLInputRecording& Current = Segments.Last();

	FSLInputFrame& Frame = Current.Frames.Add_GetRef(Measure(Controller));
	Frame.TimeSec = Current.DurationSec;

	for (FSLInputEvent& Event : Arrived)
	{
		Event.TimeSec = Current.DurationSec;
		const bool bStick = Event.Event == IE_Axis && FKey(Event.Key).IsGamepadKey();
		if (IsPress(Event) || (bStick && Event.Amount != 0.0f))
		{
			Held.Add(Event.Key, Event);
		}
		else if (Event.Event == IE_Released || bStick)
		{
			Held.Remove(Event.Key);
		}
		Current.Events.Add(Event);
	}
	Arrived.Reset();
	Current.DurationSec += DeltaSec;
}

bool USLInputRecorder::NeedsSegment(const ASLPlayerController& Controller) const
{
	if (Segments.IsEmpty())
	{
		return true;
	}
	const double OverSec = Segments.Last().DurationSec - SegmentSec;
	const UCharacterMovementComponent* const Movement = FindMovement(Controller);
	// Mitten im Klettern oder Einsteigen fehlt dem Spielstand die halbe Bewegung.
	const bool bCalm = Movement == nullptr || Movement->IsMovingOnGround() || Movement->IsFalling();
	return OverSec >= 0.0 && (bCalm || OverSec >= MaxDelaySec);
}

void USLInputRecorder::BeginSegment(ASLPlayerController& Controller)
{
	// Fällt der älteste Abschnitt weg, müssen die übrigen vollen noch für KeepSec reichen.
	while ((Segments.Num() - 1) * SegmentSec >= KeepSec)
	{
		Segments.RemoveAt(0);
	}

	FSLInputRecording& Next = Segments.AddDefaulted_GetRef();
	if (USLSaveSubsystem* const Saves = USLSaveSubsystem::Get(&Controller))
	{
		Next.Start = Saves->Capture();
		Next.Start.Header.Preview.Reset();
	}
	for (const TPair<FName, FSLInputEvent>& Pair : Held)
	{
		Next.Held.Add(Pair.Value);
	}
	FSLInputSeed& Seed = Next.Seeds.AddDefaulted_GetRef();
	Seed.Seed = static_cast<int32>(FPlatformTime::Cycles());
	SeedRandom(Seed.Seed);
}

FSLInputRecording USLInputRecorder::GetRecording() const
{
	// Von hinten so viele Abschnitte, dass KeepSec erreicht ist.
	double LengthSec = 0.0;
	int32 First = Segments.Num();
	while (First > 0 && LengthSec < KeepSec)
	{
		--First;
		LengthSec += Segments[First].DurationSec;
	}
	FSLInputRecording Whole;
	for (int32 Index = First; Index < Segments.Num(); ++Index)
	{
		if (Index == First)
		{
			Whole = Segments[Index];
		}
		else
		{
			Whole.Append(Segments[Index]);
		}
	}
	if (const ASLPlayerController* const Controller = Owner.Get(); Controller != nullptr && !Whole.Frames.IsEmpty() && bRecording)
	{
		// Schlusspunkt, damit auch der Weg des letzten Bildes zählt.
		FSLInputFrame& End = Whole.Frames.Add_GetRef(Measure(*Controller));
		End.TimeSec = Whole.DurationSec;
	}
	return Whole;
}

// ---- Wiedergabe ----

bool USLInputRecorder::StartReplay(ASLPlayerController& Controller, const FSLInputRecording& NewRecording)
{
	USLSaveSubsystem* const Saves = USLSaveSubsystem::Get(&Controller);
	if (!NewRecording.IsValid() || Saves == nullptr)
	{
		UE_LOG(LogSLCore, Error, TEXT("Es gibt noch keine Aufnahme zum Abspielen"));
		return false;
	}
	StopReplay();
	// Kopie zuerst: NewRecording kann aus diesem Rekorder stammen.
	Recording = NewRecording;
	StopRecording();
	Controller.FlushPressedKeys();
	if (!Saves->Apply(Recording.Start))
	{
		return false;
	}
	RestoreMotion(Controller, Recording.Frames[0]);

	Owner = &Controller;
	BuildSchedule();
	NextScheduled = 0;
	NextSeed = 0;
	Step = 0;
	Drift = FDrift();
	ReplayStartSec = FPlatformTime::Seconds();
	bOldFixedStep = FApp::UseFixedTimeStep();
	OldStepSec = FApp::GetFixedDeltaTime();
	FApp::SetUseFixedTimeStep(true);
	FApp::SetFixedDeltaTime(ReplayStepSec);
	bReplaying = true;
	UE_LOG(LogSLCore, Display, TEXT("Wiedergabe von %.1f s mit %d Eingaben"), Recording.DurationSec, Recording.Events.Num());
	return true;
}

void USLInputRecorder::RestoreMotion(const ASLPlayerController& Controller, const FSLInputFrame& Frame)
{
	if (UCharacterMovementComponent* const Movement = FindMovement(Controller))
	{
		if (Frame.bFalling)
		{
			Movement->SetMovementMode(MOVE_Falling);
		}
		Movement->Velocity = Frame.Velocity;
	}
}

void USLInputRecorder::BuildSchedule()
{
	// Jede Taste rückt auf ein ganzes Bild. Damit sich die Rundungsfehler nicht aufsummieren, gleicht das Loslassen
	// aus, was dieselbe Taste bisher zu kurz oder zu lang gedrückt war.
	struct FHold
	{
		double PressSec = 0.0;
		int32 PressStep = 0;
		double MissingSec = 0.0;
		bool bDown = false;
	};
	TMap<FName, FHold> Holds;
	for (const FSLInputEvent& Event : Recording.Held)
	{
		Holds.FindOrAdd(Event.Key).bDown = IsPress(Event);
	}

	Schedule.Reset(Recording.Events.Num());
	for (int32 Index = 0; Index < Recording.Events.Num(); ++Index)
	{
		const FSLInputEvent& Event = Recording.Events[Index];
		FScheduled& Item = Schedule.AddDefaulted_GetRef();
		Item.EventIndex = Index;
		Item.Step = FMath::RoundToInt32(Event.TimeSec / ReplayStepSec);
		if (IsPress(Event))
		{
			FHold& Hold = Holds.FindOrAdd(Event.Key);
			Hold.PressSec = Event.TimeSec;
			Hold.PressStep = Item.Step;
			Hold.bDown = true;
		}
		else if (FHold* const Hold = Event.Event == IE_Released ? Holds.Find(Event.Key) : nullptr; Hold != nullptr && Hold->bDown)
		{
			const double WantedSec = Event.TimeSec - Hold->PressSec + Hold->MissingSec;
			const int32 StepCount = FMath::Max(Event.TimeSec > Hold->PressSec ? 1 : 0, FMath::RoundToInt32(WantedSec / ReplayStepSec));
			Item.Step = Hold->PressStep + StepCount;
			Hold->MissingSec = WantedSec - StepCount * ReplayStepSec;
			Hold->bDown = false;
		}
	}
	// Dieselbe Taste behält ihre Reihenfolge, auch wenn Drücken und Loslassen ins selbe Bild fallen.
	Schedule.StableSort([](const FScheduled& Left, const FScheduled& Right) { return Left.Step < Right.Step; });
}

void USLInputRecorder::ReplayFrame(ASLPlayerController& Controller)
{
	const double TimeSec = Step * ReplayStepSec;
	const FSLInputFrame Recorded = Recording.GetFrameAt(TimeSec);
	Drift.EndCm = FVector::Dist(Recorded.Location, Measure(Controller).Location);
	Drift.MaxCm = FMath::Max(Drift.MaxCm, Drift.EndCm);
	if (TimeSec >= Recording.DurationSec)
	{
		StopReplay();
		UE_LOG(LogSLCore, Display, TEXT("Wiedergabe beendet: am Ende %.1f cm neben der Aufnahme, unterwegs hoechstens %.1f cm, ausgeglichen %.0f cm"),
			Drift.EndCm, Drift.MaxCm, Drift.CorrectedCm);
		return;
	}
	CorrectDrift(Controller, Recorded.Location);

	while (Recording.Seeds.IsValidIndex(NextSeed) && Recording.Seeds[NextSeed].TimeSec <= TimeSec + ReplayStepSec / 2.0)
	{
		SeedRandom(Recording.Seeds[NextSeed].Seed);
		++NextSeed;
	}
	Controller.SetControlRotation(Recorded.View);
	if (Step == 0)
	{
		for (const FSLInputEvent& Event : Recording.Held)
		{
			Send(Controller, Event);
		}
	}
	for (; Schedule.IsValidIndex(NextScheduled) && Schedule[NextScheduled].Step <= Step; ++NextScheduled)
	{
		Send(Controller, Recording.Events[Schedule[NextScheduled].EventIndex]);
	}
	++Step;

	if (bPaced)
	{
		// Mit festem Schritt wartet die Engine nicht von selbst. Ohne diese Pause liefe alles im Zeitraffer.
		const double AheadSec = TimeSec - (FPlatformTime::Seconds() - ReplayStartSec);
		if (AheadSec > 0.0)
		{
			FPlatformProcess::Sleep(static_cast<float>(FMath::Min(AheadSec, ReplayStepSec)));
		}
	}
}

void USLInputRecorder::CorrectDrift(const ASLPlayerController& Controller, const FVector& RecordedLocation)
{
	// Die Aufnahme lief mit wechselnder Bildrate. Jede Taste rückt deshalb um bis zu 8 ms, und nach einer Minute wären das über 50 cm.
	// Beim Klettern, Einsteigen und Fahren bleibt der Ort in Ruhe.
	const UCharacterMovementComponent* const Movement = FindMovement(Controller);
	if (Movement == nullptr || (!Movement->IsMovingOnGround() && !Movement->IsFalling()))
	{
		return;
	}
	ACharacter* const Character = Movement->GetCharacterOwner();
	const FVector Error = RecordedLocation - Character->GetActorLocation();
	if (Error.Size() > MaxCorrectionCm)
	{
		return;
	}
	// Nur waagerecht, die Höhe bestimmt der Boden. Mit Sweep, damit die Figur nicht in eine Wand rutscht.
	const FVector Offset(Error.X * CorrectionShare, Error.Y * CorrectionShare, 0.0);
	Character->AddActorWorldOffset(Offset, /*bSweep*/ true);
	Drift.CorrectedCm += Offset.Size();
}

void USLInputRecorder::Send(ASLPlayerController& Controller, const FSLInputEvent& Event)
{
	const TGuardValue<bool> Guard(bSending, true);
	Controller.InputKey(FInputKeyEventArgs::CreateSimulated(FKey(Event.Key), static_cast<EInputEvent>(Event.Event), Event.Amount, Event.SampleCount));
}

void USLInputRecorder::StopReplay()
{
	if (!bReplaying)
	{
		return;
	}
	bReplaying = false;
	FApp::SetUseFixedTimeStep(bOldFixedStep);
	FApp::SetFixedDeltaTime(OldStepSec);
	if (ASLPlayerController* const Controller = Owner.Get())
	{
		Controller->FlushPressedKeys();
	}
}
