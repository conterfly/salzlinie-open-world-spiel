// Tests für Modul 002 (Architektur). Start über Tools/Test.ps1 -Filter SL.Core.002

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Interfaces/SLCameraDirector.h"
#include "Interfaces/SLCrowdQuery.h"
#include "Interfaces/SLDamageable.h"
#include "Interfaces/SLDialogue.h"
#include "Interfaces/SLDispatch.h"
#include "Interfaces/SLEffects.h"
#include "Interfaces/SLGroundTracks.h"
#include "Interfaces/SLInteractable.h"
#include "Interfaces/SLInventory.h"
#include "Interfaces/SLMission.h"
#include "Interfaces/SLNpcMemory.h"
#include "Interfaces/SLNightLights.h"
#include "Interfaces/SLPlantTouch.h"
#include "Interfaces/SLPricing.h"
#include "Interfaces/SLRoadGraph.h"
#include "Interfaces/SLSaveable.h"
#include "Interfaces/SLStreaming.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "Interfaces/SLVehicleSim.h"
#include "Interfaces/SLWallet.h"
#include "Interfaces/SLWanted.h"
#include "Interfaces/SLWaterQuery.h"
#include "Interfaces/SLWeather.h"
#include "Interfaces/SLWorldClock.h"
#include "Misc/AutomationTest.h"
#include "SLClockSettings.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLGameplayTags.h"
#include "SLMeasure.h"
#include "SLServices.h"
#include "SLTestClock.h"
#include "SLTestGame.h"
#include "SLTestListener.h"
#include "SLTestWorld.h"
#include "SLWorldClockSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SLArchitectureTests
{
	/** Prüft eine Schnittstelle ohne Anbieter, mit und ohne laufendes Spiel. */
	template <typename InterfaceType>
	void TestNullService(FAutomationTestBase& Test, const USLServices& Services, const TCHAR* Name)
	{
		Test.TestFalse(FString::Printf(TEXT("%s hat keinen Anbieter"), Name), Services.HasProvider<InterfaceType>());
		Test.TestTrue(FString::Printf(TEXT("%s liefert einen Ersatz"), Name), Services.Find<InterfaceType>() != nullptr);
		Test.TestTrue(FString::Printf(TEXT("%s liefert auch ohne Spiel einen Ersatz"), Name), USLServices::Find<InterfaceType>(nullptr) != nullptr);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLServiceNeverNullTest,
	"SL.Core.002.ServiceNeverNull",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLServiceNeverNullTest::RunTest(const FString& Parameters)
{
	using namespace SLArchitectureTests;

	const FSLTestWorld World;
	const USLServices* const Services = &World.GetServices();
	TestNullService<ISLWorldClock>(*this, *Services, TEXT("ISLWorldClock"));
	TestNullService<ISLSaveable>(*this, *Services, TEXT("ISLSaveable"));
	TestNullService<ISLSurfaceQuery>(*this, *Services, TEXT("ISLSurfaceQuery"));
	TestNullService<ISLGroundTracks>(*this, *Services, TEXT("ISLGroundTracks"));
	TestNullService<ISLPlantTouch>(*this, *Services, TEXT("ISLPlantTouch"));
	TestNullService<ISLEffects>(*this, *Services, TEXT("ISLEffects"));
	TestNullService<ISLNightLights>(*this, *Services, TEXT("ISLNightLights"));
	TestNullService<ISLWaterQuery>(*this, *Services, TEXT("ISLWaterQuery"));
	TestNullService<ISLStreaming>(*this, *Services, TEXT("ISLStreaming"));
	TestNullService<ISLRoadGraph>(*this, *Services, TEXT("ISLRoadGraph"));
	TestNullService<ISLWeather>(*this, *Services, TEXT("ISLWeather"));
	TestNullService<ISLCameraDirector>(*this, *Services, TEXT("ISLCameraDirector"));
	TestNullService<ISLInteractable>(*this, *Services, TEXT("ISLInteractable"));
	TestNullService<ISLVehicleSim>(*this, *Services, TEXT("ISLVehicleSim"));
	TestNullService<ISLDamageable>(*this, *Services, TEXT("ISLDamageable"));
	TestNullService<ISLCrowdQuery>(*this, *Services, TEXT("ISLCrowdQuery"));
	TestNullService<ISLNpcMemory>(*this, *Services, TEXT("ISLNpcMemory"));
	TestNullService<ISLDispatch>(*this, *Services, TEXT("ISLDispatch"));
	TestNullService<ISLWanted>(*this, *Services, TEXT("ISLWanted"));
	TestNullService<ISLInventory>(*this, *Services, TEXT("ISLInventory"));
	TestNullService<ISLWallet>(*this, *Services, TEXT("ISLWallet"));
	TestNullService<ISLPricing>(*this, *Services, TEXT("ISLPricing"));
	TestNullService<ISLMission>(*this, *Services, TEXT("ISLMission"));
	TestNullService<ISLDialogue>(*this, *Services, TEXT("ISLDialogue"));
	if (HasAnyErrors())
	{
		return false;
	}

	// Sichere Rückgabewerte, auf die sich andere Module verlassen.
	TestEqual(TEXT("Reibwert ohne Gelaende"), Services->Find<ISLSurfaceQuery>()->QuerySurface(FVector::ZeroVector).Friction, 1.0f);
	TestTrue(TEXT("Wetter ist klar"), Services->Find<ISLWeather>()->GetWeather().Current == ESLWeather::Clear);
	TestTrue(TEXT("Welt gilt als geladen"), Services->Find<ISLStreaming>()->IsReady(FVector::ZeroVector));
	TestFalse(TEXT("Ohne Konto keine Zahlung"), Services->Find<ISLWallet>()->TryPay(100, FGameplayTag()));
	TestEqual(TEXT("Keine Fahndung"), Services->Find<ISLWanted>()->GetLevel(), 0);
	TestTrue(TEXT("Ort liegt nicht unter Wasser"), Services->Find<ISLWaterQuery>()->GetWaterHeight(FVector::ZeroVector) < -1.0e6f);

	// Abrufzeit messen. Die Summe verhindert, dass der Compiler die Schleife entfernt.
	constexpr int32 CallsPerRun = 100000;
	constexpr double MaxCallUs = 0.2;
	int32 Checksum = 0;
	const FSLMeasure CallUs = FSLMeasure::Repeat([Services, &Checksum]()
	{
		const FSLMeasure RunMs = FSLMeasure::TimeMs([Services, &Checksum]()
		{
			for (int32 Call = 0; Call < CallsPerRun; ++Call)
			{
				Checksum += Services->Find<ISLWanted>()->GetLevel();
			}
		}, 1);
		return RunMs.Mean * 1000.0 / CallsPerRun;
	});
	TestEqual(TEXT("Pruefsumme"), Checksum, 0);
	CallUs.Check(*this, TEXT("Dienst-Abruf"), TEXT("us"), MaxCallUs);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLServiceWrapperTest,
	"SL.Core.002.ServiceWrapper",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLServiceWrapperTest::RunTest(const FString& Parameters)
{
	const FSLTestWorld World;
	USLServices* const Services = &World.GetServices();
	ISLWorldClock* const NullClock = Services->Find<ISLWorldClock>();
	USLTestClock* const Provider = NewObject<USLTestClock>();
	USLTestClock* const Wrapper = NewObject<USLTestClock>();
	ISLWorldClock* const Inner = Provider;
	ISLWorldClock* const Outer = Wrapper;

	// Die Hülle darf vor dem Anbieter da sein, denn niemand legt die Reihenfolge der Subsysteme fest.
	TestTrue(TEXT("Huelle ohne Anbieter"), Services->RegisterWrapper<ISLWorldClock>(Wrapper));
	TestTrue(TEXT("Die Huelle fragt den Ersatz"), Services->FindWrapped<ISLWorldClock>() == NullClock);
	Services->Register<ISLWorldClock>(Provider);
	TestTrue(TEXT("Alle anderen bekommen die Huelle"), Services->Find<ISLWorldClock>() == Outer);
	TestTrue(TEXT("Die Huelle fragt den Anbieter"), Services->FindWrapped<ISLWorldClock>() == Inner);

	Services->UnregisterWrapper<ISLWorldClock>(Provider);
	TestTrue(TEXT("Nur die Huelle selbst kann sich abmelden"), Services->Find<ISLWorldClock>() == Outer);
	Services->UnregisterWrapper<ISLWorldClock>(Wrapper);
	TestTrue(TEXT("Danach antwortet wieder der Anbieter"), Services->Find<ISLWorldClock>() == Inner);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLServiceOverrideTest,
	"SL.Core.002.ServiceOverride",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLServiceOverrideTest::RunTest(const FString& Parameters)
{
	const FSLTestWorld World;
	USLServices* const Services = &World.GetServices();

	ISLWorldClock* const NullClock = Services->Find<ISLWorldClock>();
	USLTestClock* const TestClock = NewObject<USLTestClock>();
	ISLWorldClock* const Expected = TestClock;

	TestTrue(TEXT("Anmeldung gelingt"), Services->Register<ISLWorldClock>(TestClock));
	TestTrue(TEXT("Erneute Anmeldung desselben Anbieters ist erlaubt"), Services->Register<ISLWorldClock>(TestClock));
	TestTrue(TEXT("Der echte Dienst kommt zurueck"), Services->Find<ISLWorldClock>() == Expected);
	TestTrue(TEXT("Auch ueber den Weltkontext"), USLServices::Find<ISLWorldClock>(World.GetWorld()) == Expected);
	TestEqual(TEXT("Aufruf erreicht den Anbieter"), Services->Find<ISLWorldClock>()->GetGameDay(), 7);
	Services->Find<ISLWorldClock>()->SetTimeScale(2.0f);
	TestEqual(TEXT("Parameter kommen an"), TestClock->LastTimeScale, 2.0f);

	Services->Unregister<ISLWorldClock>(NewObject<USLTestClock>());
	TestTrue(TEXT("Ein Fremder kann den Anbieter nicht abmelden"), Services->Find<ISLWorldClock>() == Expected);

	Services->Unregister<ISLWorldClock>(TestClock);
	TestTrue(TEXT("Nach der Abmeldung kommt wieder der Ersatz"), Services->Find<ISLWorldClock>() == NullClock);

	Services->Register<ISLWorldClock>(TestClock);
	TestClock->MarkAsGarbage();
	TestTrue(TEXT("Ein zerstoerter Anbieter wird durch den Ersatz ersetzt"), Services->Find<ISLWorldClock>() == NullClock);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLClockDayTest,
	"SL.Core.002.ClockDay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLClockDayTest::RunTest(const FString& Parameters)
{
	const FSLTestGame Game;
	USLWorldClockSubsystem* const Clock = Game.GetWorld()->GetSubsystem<USLWorldClockSubsystem>();
	USLEventBus* const EventBus = USLEventBus::Get(Game.GetWorld());
	if (!TestNotNull(TEXT("Weltuhr"), Clock) || !TestNotNull(TEXT("Ereignisbus"), EventBus))
	{
		return false;
	}

	// Standardwerte statt Asset, damit Änderungen an DA_ClockSettings den Test nicht brechen.
	Clock->ApplySettings(*NewObject<USLClockSettings>());
	Clock->OnWorldBeginPlay(*Game.GetWorld());
	ISLWorldClock* const Service = USLServices::Find<ISLWorldClock>(Game.GetWorld());
	TestTrue(TEXT("Die Uhr ist als Dienst angemeldet"), Service == static_cast<ISLWorldClock*>(Clock));
	TestEqual(TEXT("Startstunde"), Service->GetGameHour(), 8.0f);
	TestEqual(TEXT("Starttag"), Service->GetGameDay(), 0);

	USLTestListener* const Listener = NewObject<USLTestListener>();
	EventBus->Subscribe(SLTags::Event_Time_HourChanged, FSLEventDelegate::CreateUObject(Listener, &USLTestListener::OnEvent));

	// Ein Spieltag dauert 48 min, bei Zeitfaktor 60 also 48 s. 1/64 s ist in float exakt darstellbar,
	// daher stammt jede Abweichung aus der Uhr und nicht aus dem Test.
	constexpr float TimeScale = 60.0f;
	constexpr float FrameSec = 1.0f / 64.0f;
	constexpr int32 FrameCount = 48 * 64;
	Service->SetTimeScale(TimeScale);
	for (int32 Frame = 0; Frame < FrameCount; ++Frame)
	{
		Clock->Tick(FrameSec);
	}

	// Eine Spielstunde entspricht bei Zeitfaktor 1 genau 120 echten Sekunden.
	const double ErrorSec = FMath::Abs(Clock->GetTotalGameHours() - 32.0) * 120.0;
	TestTrue(FString::Printf(TEXT("Abweichung %.6f s nach einem Spieltag liegt unter 0,1 s"), ErrorSec), ErrorSec < 0.1);
	TestEqual(TEXT("HourChanged-Ereignisse"), Listener->CallCount, 24);
	TestEqual(TEXT("Letzte gemeldete Stunde"), Listener->LastHour, 8);
	TestEqual(TEXT("Ein Tag ist vergangen"), Service->GetGameDay(), 1);

	// Zeitfaktor 0 hält die Uhr an, und zwar ab dem nächsten Frame.
	const double StoppedAt = Clock->GetTotalGameHours();
	Service->SetTimeScale(0.0f);
	Clock->Tick(1.0f);
	TestTrue(TEXT("Zeitfaktor 0 haelt die Uhr an"), Clock->GetTotalGameHours() == StoppedAt);

	// Ein Ruckler von 5 s bei Zeitfaktor 60 überspringt 2,5 Stunden, trotzdem darf keine Meldung fehlen.
	Service->SetTimeScale(TimeScale);
	Clock->Tick(5.0f);
	TestEqual(TEXT("Alle Stunden trotz Ruckler gemeldet"), Listener->CallCount, 26);

	AddInfo(FString::Printf(TEXT("Uhrfehler nach einem Spieltag: %.6f s"), ErrorSec));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLBusThroughputTest,
	"SL.Core.002.BusThroughput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLBusThroughputTest::RunTest(const FString& Parameters)
{
	constexpr int32 EventCount = 1000;
	constexpr int32 ListenerCount = 5;
	constexpr double MaxRunMs = 0.5;

	const FSLTestGame Game;
	USLEventBus* const EventBus = USLEventBus::Get(Game.GetWorld());
	if (!TestNotNull(TEXT("Ereignisbus"), EventBus))
	{
		return false;
	}

	TArray<USLTestListener*> Listeners;
	for (int32 Index = 0; Index < ListenerCount; ++Index)
	{
		USLTestListener* const Listener = NewObject<USLTestListener>();
		EventBus->Subscribe(SLTags::Event_Time_HourChanged, FSLEventDelegate::CreateUObject(Listener, &USLTestListener::OnEvent));
		Listeners.Add(Listener);
	}

	const auto SendAll = [EventBus]()
	{
		FSLHourPayload Payload;
		for (int32 Event = 0; Event < EventCount; ++Event)
		{
			Payload.Hour = Event % 24;
			EventBus->BroadcastStruct(SLTags::Event_Time_HourChanged, Payload);
		}
	};

	// Ein Lauf zum Aufwärmen, er zählt nur für die Aufrufe.
	SendAll();
	int32 CallCount = 0;
	for (const USLTestListener* const Listener : Listeners)
	{
		CallCount += Listener->CallCount;
	}
	TestEqual(TEXT("Aufrufe bei 1.000 Ereignissen und 5 Empfaengern"), CallCount, EventCount * ListenerCount);

	FSLMeasure::TimeMs(SendAll).Check(*this, TEXT("1.000 Ereignisse x 5 Empfaenger"), TEXT("ms"), MaxRunMs);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLBusUnsubscribeInCallbackTest,
	"SL.Core.002.BusUnsubscribeInCallback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLBusUnsubscribeInCallbackTest::RunTest(const FString& Parameters)
{
	const FSLTestGame Game;
	USLEventBus* const EventBus = USLEventBus::Get(Game.GetWorld());
	if (!TestNotNull(TEXT("Ereignisbus"), EventBus))
	{
		return false;
	}

	const FGameplayTag Tag = SLTags::Event_Save_Completed;
	USLTestListener* const Owner = NewObject<USLTestListener>();
	USLTestListener* const Last = NewObject<USLTestListener>();
	USLTestListener* const Late = NewObject<USLTestListener>();
	FSLEventHandle SelfHandle;
	FSLEventHandle LastHandle;
	FSLEventHandle LateHandle;
	int32 SelfCalls = 0;

	// Der erste Empfänger meldet sich und den letzten ab und meldet einen neuen an.
	SelfHandle = EventBus->Subscribe(Tag, FSLEventDelegate::CreateWeakLambda(Owner,
		[&](FGameplayTag, const FInstancedStruct&)
		{
			++SelfCalls;
			EventBus->Unsubscribe(SelfHandle);
			EventBus->Unsubscribe(LastHandle);
			LateHandle = EventBus->Subscribe(Tag, FSLEventDelegate::CreateUObject(Late, &USLTestListener::OnEvent));

			// Ein Ereignis im Ereignis ist schon das nächste: Es erreicht nur noch den neuen Empfänger.
			EventBus->BroadcastStruct(Tag, FSLSavePayload());
		}));
	LastHandle = EventBus->Subscribe(Tag, FSLEventDelegate::CreateUObject(Last, &USLTestListener::OnEvent));

	EventBus->BroadcastStruct(Tag, FSLSavePayload());
	TestEqual(TEXT("Erster Empfaenger im laufenden Ereignis"), SelfCalls, 1);
	TestEqual(TEXT("Abmeldung wirkt erst ab dem naechsten Ereignis"), Last->CallCount, 1);
	TestEqual(TEXT("Neuer Empfaenger bekommt nur das innere Ereignis"), Late->CallCount, 1);
	TestFalse(TEXT("Kennung ist zurueckgesetzt"), SelfHandle.IsValid());
	TestEqual(TEXT("Abgemeldete Eintraege sind entfernt"), EventBus->GetSubscriberCount(Tag), 1);

	EventBus->BroadcastStruct(Tag, FSLSavePayload());
	TestEqual(TEXT("Danach 0 weitere Aufrufe"), SelfCalls, 1);
	TestEqual(TEXT("Auch der letzte Empfaenger bleibt abgemeldet"), Last->CallCount, 1);
	TestEqual(TEXT("Der neue Empfaenger ist angemeldet"), Late->CallCount, 2);

	EventBus->Unsubscribe(LateHandle);
	EventBus->Unsubscribe(LateHandle);
	TestEqual(TEXT("Doppeltes Abmelden ist erlaubt"), EventBus->GetSubscriberCount(Tag), 0);

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLBusDeadListenerTest,
	"SL.Core.002.BusDeadListener",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLBusDeadListenerTest::RunTest(const FString& Parameters)
{
	const FSLTestGame Game;
	USLEventBus* const EventBus = USLEventBus::Get(Game.GetWorld());
	if (!TestNotNull(TEXT("Ereignisbus"), EventBus))
	{
		return false;
	}

	const FGameplayTag Tag = SLTags::Event_Save_Completed;
	USLTestListener* const Dead = NewObject<USLTestListener>();
	USLTestListener* const Alive = NewObject<USLTestListener>();
	EventBus->Subscribe(Tag, FSLEventDelegate::CreateUObject(Dead, &USLTestListener::OnEvent));
	EventBus->Subscribe(Tag, FSLEventDelegate::CreateUObject(Alive, &USLTestListener::OnEvent));
	TestEqual(TEXT("Zwei Empfaenger angemeldet"), EventBus->GetSubscriberCount(Tag), 2);

	Dead->MarkAsGarbage();
	EventBus->BroadcastStruct(Tag, FSLSavePayload());
	TestEqual(TEXT("Zerstoerter Empfaenger wird nicht aufgerufen"), Dead->CallCount, 0);
	TestEqual(TEXT("Lebender Empfaenger wird aufgerufen"), Alive->CallCount, 1);
	TestEqual(TEXT("Eintrag ist entfernt"), EventBus->GetSubscriberCount(Tag), 1);

	return !HasAnyErrors();
}

#endif // WITH_DEV_AUTOMATION_TESTS
