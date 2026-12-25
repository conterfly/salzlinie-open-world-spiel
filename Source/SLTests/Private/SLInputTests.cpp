// Tests für Modul 003 (Eingabe). Start über Tools/Test.ps1 -Filter SL.Core.003

#include "CoreMinimal.h"
#include "EnhancedPlayerInput.h"
#include "Input/SLInputComponent.h"
#include "Input/SLInputContextStack.h"
#include "Input/SLInputModifierStick.h"
#include "Input/SLInputTags.h"
#include "Input/SLKeybindSettings.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "SLPlayerController.h"
#include "SLTestInputReceiver.h"
#include "SLTestPlayer.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLBindByTagTest,
	"SL.Core.003.BindByTag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLBindByTagTest::RunTest(const FString& Parameters)
{
	FSLTestPlayer Player;
	if (!TestTrue(TEXT("Testspieler ist bereit"), Player.IsReady()))
	{
		return false;
	}
	const TStrongObjectPtr<USLTestInputReceiver> Receiver(NewObject<USLTestInputReceiver>());
	const FEnhancedInputActionEventBinding* const Binding =
		Player.GetInput()->BindByTag(SLInputTags::Jump, ETriggerEvent::Started, Receiver.Get(), &USLTestInputReceiver::OnFirst);
	TestTrue(TEXT("Tag Jump ist gebunden"), Binding != nullptr);

	Player.Press(EKeys::SpaceBar);
	Player.Step();
	TestEqual(TEXT("Aufrufe im Frame nach dem Druck"), Receiver->FirstCount, 1);

	Player.Step(0.5f);
	Player.Release(EKeys::SpaceBar);
	Player.Step(0.1f);
	TestEqual(TEXT("Aufrufe nach Halten und Loslassen"), Receiver->FirstCount, 1);

	Player.Press(EKeys::Gamepad_FaceButton_Bottom);
	Player.Step();
	TestEqual(TEXT("Aufrufe nach dem Druck auf dem Gamepad"), Receiver->FirstCount, 2);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLContextPriorityTest,
	"SL.Core.003.ContextPriority",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLContextPriorityTest::RunTest(const FString& Parameters)
{
	FSLTestPlayer Player;
	if (!TestTrue(TEXT("Testspieler ist bereit"), Player.IsReady()))
	{
		return false;
	}
	ASLPlayerController* const Controller = Player.GetController();
	const TStrongObjectPtr<USLTestInputReceiver> Receiver(NewObject<USLTestInputReceiver>());
	Player.GetInput()->BindByTag(SLInputTags::Move, ETriggerEvent::Triggered, Receiver.Get(), &USLTestInputReceiver::OnMove);

	// Gegenprobe: Ohne Menü bewegt W die Figur nach vorn.
	TestTrue(TEXT("OnFoot ist aktiv"), Controller->GetContextStack()->IsActive(ESLInputContext::OnFoot));
	Player.Press(EKeys::W);
	Player.Step();
	TestEqual(TEXT("Bewegung ohne Menue"), Receiver->MoveCount, 1);
	TestTrue(TEXT("W bewegt nach vorn"), Receiver->LastMove.Equals(FVector2D(0.0, 1.0), 0.001));
	Player.Release(EKeys::W);
	Player.Step();

	TestTrue(TEXT("Menue liegt auf dem Stapel"), Controller->PushInputContext(ESLInputContext::UI));
	TestFalse(TEXT("Doppelter Kontext wird abgelehnt"), Controller->PushInputContext(ESLInputContext::UI));
	TestTrue(TEXT("Menue ist aktiv"), Controller->GetContextStack()->IsActive(ESLInputContext::UI));
	TestFalse(TEXT("OnFoot ist verdeckt"), Controller->GetContextStack()->IsActive(ESLInputContext::OnFoot));
	Player.ApplyContexts();

	Receiver->MoveCount = 0;
	Player.Press(EKeys::W);
	Player.Step(0.1f);
	TestEqual(TEXT("Bewegung bei offenem Menue"), Receiver->MoveCount, 0);
	Player.Release(EKeys::W);
	Player.Step();

	// Nach dem Schließen geht es weiter, und Zielen verdeckt nichts.
	TestTrue(TEXT("Menue geschlossen"), Controller->PopInputContext(ESLInputContext::UI));
	TestTrue(TEXT("Zielen liegt auf dem Stapel"), Controller->PushInputContext(ESLInputContext::Aim));
	TestTrue(TEXT("OnFoot bleibt beim Zielen aktiv"), Controller->GetContextStack()->IsActive(ESLInputContext::OnFoot));
	Player.ApplyContexts();
	Player.Press(EKeys::W);
	Player.Step();
	TestEqual(TEXT("Bewegung beim Zielen"), Receiver->MoveCount, 1);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLDeadZoneTest,
	"SL.Core.003.DeadZone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLDeadZoneTest::RunTest(const FString& Parameters)
{
	FSLTestPlayer Player;
	if (!TestTrue(TEXT("Testspieler ist bereit"), Player.IsReady()))
	{
		return false;
	}
	const UEnhancedPlayerInput* const PlayerInput = Cast<UEnhancedPlayerInput>(Player.GetController()->PlayerInput);
	const TStrongObjectPtr<USLInputModifierStick> Modifier(NewObject<USLInputModifierStick>());
	const auto GetResponse = [&Modifier, PlayerInput](double X, double Y)
	{
		return Modifier->ModifyRaw(PlayerInput, FInputActionValue(FVector2D(X, Y)), 0.0f).Get<FVector2D>();
	};

	TestTrue(TEXT("Stickwert 0,14 ergibt 0"), GetResponse(0.14, 0.0).IsZero());
	TestTrue(TEXT("Stickwert 0,16 ist groesser 0"), GetResponse(0.16, 0.0).X > 0.0);
	TestTrue(TEXT("Stickwert -0,16 ist kleiner 0"), GetResponse(-0.16, 0.0).X < 0.0);
	TestTrue(TEXT("Voller Ausschlag ergibt 1"), FMath::IsNearlyEqual(GetResponse(0.0, 1.0).Y, 1.0, 0.001));
	// Mitte des nutzbaren Wegs: 0,5 hoch 1,5
	TestTrue(TEXT("Exponent 1,5"), FMath::IsNearlyEqual(GetResponse(0.575, 0.0).X, 0.35355, 0.001));

	USLKeybindSettings* const Settings = Player.GetController()->GetKeybindSettings();
	FSLInputTuning Tuning;
	Tuning.StickDeadZone01 = 0.9f;
	Settings->SetTuning(Tuning);
	TestTrue(TEXT("Totzone endet bei 0,40"), GetResponse(0.39, 0.0).IsZero() && GetResponse(0.41, 0.0).X > 0.0);
	Tuning.StickDeadZone01 = 0.0f;
	Settings->SetTuning(Tuning);
	TestTrue(TEXT("Totzone beginnt bei 0,05"), GetResponse(0.04, 0.0).IsZero() && GetResponse(0.06, 0.0).X > 0.0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLHoldVsTapTest,
	"SL.Core.003.HoldVsTap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLHoldVsTapTest::RunTest(const FString& Parameters)
{
	FSLTestPlayer Player;
	if (!TestTrue(TEXT("Testspieler ist bereit"), Player.IsReady()))
	{
		return false;
	}

	// Dieselbe Gamepad-Taste: Tippen weicht aus, Halten duckt.
	const FKey Key = EKeys::Gamepad_FaceButton_Right;
	const TStrongObjectPtr<USLTestInputReceiver> Receiver(NewObject<USLTestInputReceiver>());
	Player.GetInput()->BindByTag(SLInputTags::Dodge, ETriggerEvent::Started, Receiver.Get(), &USLTestInputReceiver::OnFirst);
	Player.GetInput()->BindByTag(SLInputTags::Crouch, ETriggerEvent::Started, Receiver.Get(), &USLTestInputReceiver::OnSecond);

	Player.Press(Key);
	Player.Step(0.20f);
	TestEqual(TEXT("Waehrend des Tippens loest nichts aus"), Receiver->FirstCount + Receiver->SecondCount, 0);
	Player.Release(Key);
	Player.Step(0.1f);
	TestEqual(TEXT("0,20 s: Tippen"), Receiver->FirstCount, 1);
	TestEqual(TEXT("0,20 s: kein Halten"), Receiver->SecondCount, 0);

	Player.Press(Key);
	Player.Step(0.30f);
	TestEqual(TEXT("0,30 s: Halten schon vor dem Loslassen"), Receiver->SecondCount, 1);
	Player.Release(Key);
	Player.Step(0.1f);
	TestEqual(TEXT("0,30 s: kein weiteres Tippen"), Receiver->FirstCount, 1);
	TestEqual(TEXT("0,30 s: Halten nur einmal"), Receiver->SecondCount, 1);

	// Fokusverlust mit gedrückter Taste ist kein Tippen.
	Player.Press(Key);
	Player.Step(0.05f);
	Player.GetController()->FlushPressedKeys();
	Player.Step(0.1f);
	TestEqual(TEXT("Fokusverlust loest nichts aus"), Receiver->FirstCount, 1);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLRemapConflictTest,
	"SL.Core.003.RemapConflict",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLRemapConflictTest::RunTest(const FString& Parameters)
{
	FSLTestPlayer Player;
	if (!TestTrue(TEXT("Testspieler ist bereit"), Player.IsReady()))
	{
		return false;
	}
	USLKeybindSettings* const Settings = Player.GetController()->GetKeybindSettings();
	const FName Jump(TEXT("OnFoot.Jump.Keyboard"));
	const FName Interact(TEXT("OnFoot.Interact.Keyboard"));
	const FKey InteractKey = Settings->GetCurrentKey(Interact);

	int32 ReportCount = 0;
	TArray<FName> Reported;
	const FDelegateHandle Handle = Settings->OnKeyConflict.AddLambda([&ReportCount, &Reported](FName, const TArray<FName>& Conflicts)
	{
		++ReportCount;
		Reported = Conflicts;
	});
	TestTrue(TEXT("Taste von Interagieren wird abgelehnt"), Settings->Rebind(Jump, InteractKey) == ESLRebindResult::Conflict);
	TestEqual(TEXT("Konflikt sofort gemeldet"), ReportCount, 1);
	TestTrue(TEXT("Gemeldet ist Interagieren"), Reported.Num() == 1 && Reported[0] == Interact);
	TestTrue(TEXT("Alte Belegung von Springen bleibt"), Settings->GetCurrentKey(Jump) == EKeys::SpaceBar);
	TestTrue(TEXT("Belegung von Interagieren bleibt"), Settings->GetCurrentKey(Interact) == InteractKey);

	// Eine freie Taste geht und wirkt im Spiel.
	const TStrongObjectPtr<USLTestInputReceiver> Receiver(NewObject<USLTestInputReceiver>());
	Player.GetInput()->BindByTag(SLInputTags::Jump, ETriggerEvent::Started, Receiver.Get(), &USLTestInputReceiver::OnFirst);
	TestTrue(TEXT("Freie Taste K wird angenommen"), Settings->Rebind(Jump, EKeys::K) == ESLRebindResult::Success);
	Player.ApplyContexts();
	Player.Press(EKeys::K);
	Player.Step();
	TestEqual(TEXT("K springt"), Receiver->FirstCount, 1);
	Player.Release(EKeys::K);
	Player.Press(EKeys::SpaceBar);
	Player.Step();
	TestEqual(TEXT("Leertaste springt nicht mehr"), Receiver->FirstCount, 1);

	TestTrue(TEXT("Gamepad-Taste passt nicht auf den Tastaturplatz"), Settings->Rebind(Jump, EKeys::Gamepad_FaceButton_Top) == ESLRebindResult::WrongKey);
	Settings->ResetAllBindings();
	TestTrue(TEXT("Standard ist wiederhergestellt"), Settings->GetCurrentKey(Jump) == EKeys::SpaceBar);
	TestEqual(TEXT("Nur ein Konflikt insgesamt"), ReportCount, 1);

	// Die Standardbelegung selbst muss frei von Konflikten sein.
	for (const FSLKeyBinding& Binding : Settings->GetBindings())
	{
		for (const FName& Other : Settings->FindConflicts(Binding.MappingName, Binding.DefaultKey))
		{
			AddError(FString::Printf(TEXT("Standardbelegung: %s und %s stoeren sich"), *Binding.MappingName.ToString(), *Other.ToString()));
		}
	}
	Settings->OnKeyConflict.Remove(Handle);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLInputBufferTest,
	"SL.Core.003.InputBuffer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLInputBufferTest::RunTest(const FString& Parameters)
{
	FSLTestPlayer Player;
	if (!TestTrue(TEXT("Testspieler ist bereit"), Player.IsReady()))
	{
		return false;
	}
	ASLPlayerController* const Controller = Player.GetController();

	// Landung nach der angegebenen Zeit: Die Figur fragt dann den Puffer und springt bei true.
	const auto JumpBeforeLanding = [&Player, Controller](float Seconds)
	{
		Player.Press(EKeys::SpaceBar);
		Player.Step();
		Player.Release(EKeys::SpaceBar);
		Player.Step(Seconds);
		return Controller->ConsumeBufferedInput(SLInputTags::Jump);
	};

	TestTrue(TEXT("Druck 140 ms vor der Landung springt"), JumpBeforeLanding(0.14f));
	TestFalse(TEXT("Derselbe Druck springt kein zweites Mal"), Controller->ConsumeBufferedInput(SLInputTags::Jump));
	TestFalse(TEXT("Druck 160 ms vor der Landung verfaellt"), JumpBeforeLanding(0.16f));

	Player.Press(EKeys::SpaceBar);
	Player.Step();
	Controller->FlushPressedKeys();
	TestFalse(TEXT("Fokusverlust leert den Puffer"), Controller->ConsumeBufferedInput(SLInputTags::Jump));
	return !HasAnyErrors();
}

#endif
