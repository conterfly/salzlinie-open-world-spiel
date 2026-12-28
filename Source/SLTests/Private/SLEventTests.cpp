// Tests für Modul 005 (Ereignisse). Start über Tools/Test.ps1 -Filter SL.Core.005

#include "CoreMinimal.h"
#include "Events/SLEventFilter.h"
#include "Events/SLEventPolicy.h"
#include "GameFramework/Actor.h"
#include "GameplayTagsManager.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLGameplayTags.h"
#include "SLMeasureLog.h"
#include "SLTestGame.h"
#include "SLTestListener.h"
#include "SLTypes.h"
#include "Tasks/Task.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SLEventTests
{
	const TCHAR* const MeasureFolder = TEXT("005_Ereignisse");

	/** Reicht für jeden Test, der nicht das Budget selbst prüft. */
	constexpr float PlentyMs = 10000.0f;

	/** Regeln aus dem Code mit eigenem Budget. */
	USLEventPolicy* MakePolicy(float BudgetMs)
	{
		USLEventPolicy* const Policy = NewObject<USLEventPolicy>();
		Policy->Rules = USLEventPolicy::GetDefaultRules();
		Policy->FrameBudgetMs = BudgetMs;
		return Policy;
	}

	FSLHourPayload MakeNumber(int32 Number)
	{
		FSLHourPayload Payload;
		Payload.Hour = Number;
		return Payload;
	}

	FSLHitInfo MakeHit(AActor* Instigator, const FVector& Location, double Damage)
	{
		FSLHitInfo Hit;
		Hit.Instigator = Instigator;
		Hit.Location = Location;
		Hit.Damage = static_cast<float>(Damage);
		return Hit;
	}

	FSLEventDelegate ToListener(const TStrongObjectPtr<USLTestListener>& Listener)
	{
		return FSLEventDelegate::CreateUObject(Listener.Get(), &USLTestListener::OnEvent);
	}

	/** Eine Uhrzeit, zu der jede Sammlung fertig ist. */
	double GetLaterSec()
	{
		return FPlatformTime::Seconds() + 10.0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEventPriorityOrderTest, "SL.Core.005.PriorityOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEventPriorityOrderTest::RunTest(const FString& Parameters)
{
	using namespace SLEventTests;
	constexpr int32 PerPriority = 10;

	const FSLTestGame Game;
	USLEventBus& Bus = *USLEventBus::Get(Game.GetWorld());
	Bus.UsePolicy(*MakePolicy(PlentyMs));
	const TStrongObjectPtr<USLTestListener> Owner(NewObject<USLTestListener>());

	const FGameplayTag Tags[] = { SLTags::Event_Character_Switched, SLTags::Event_Mission_StateChanged, SLTags::Event_Save_Completed };
	TArray<TPair<FGameplayTag, int32>> Received;
	for (const FGameplayTag& Tag : Tags)
	{
		Bus.Subscribe(Tag, FSLEventDelegate::CreateWeakLambda(Owner.Get(), [&Received](FGameplayTag EventTag, const FInstancedStruct& Payload)
		{
			Received.Emplace(EventTag, Payload.Get<FSLHourPayload>().Hour);
		}));
	}

	// Das Unwichtigste zuerst, damit die Reihenfolge des Sendens nicht zufällig passt.
	for (int32 Number = 0; Number < PerPriority; ++Number)
	{
		for (int32 Index = UE_ARRAY_COUNT(Tags) - 1; Index >= 0; --Index)
		{
			Bus.BroadcastStructQueued(Tags[Index], MakeNumber(Number));
		}
	}
	TestEqual(TEXT("Vor dem Verteilen kommt nichts an"), Received.Num(), 0);
	Bus.DispatchQueued();

	TestEqual(TEXT("Alle in einem Bild"), Received.Num(), PerPriority * static_cast<int32>(UE_ARRAY_COUNT(Tags)));
	bool bInOrder = true;
	for (int32 Index = 0; Index < Received.Num(); ++Index)
	{
		bInOrder &= Received[Index].Key == Tags[Index / PerPriority] && Received[Index].Value == Index % PerPriority;
	}
	TestTrue(TEXT("Immediate, Normal, Low und darin die Reihenfolge des Sendens"), bInOrder);

	// Ohne Budget geht je Bild ein Ereignis. Low muss trotzdem rechtzeitig drankommen.
	USLEventPolicy* const Tight = MakePolicy(0.0f);
	Bus.UsePolicy(*Tight);
	Received.Reset();
	Bus.BroadcastStructQueued(SLTags::Event_Save_Completed, MakeNumber(0));
	for (int32 Number = 0; Number < 50; ++Number)
	{
		Bus.BroadcastStructQueued(SLTags::Event_Mission_StateChanged, MakeNumber(Number));
	}
	int32 FrameCount = 0;
	while (FrameCount < 50 && !Received.ContainsByPredicate([](const TPair<FGameplayTag, int32>& Event) { return Event.Key == SLTags::Event_Save_Completed; }))
	{
		Bus.DispatchQueued();
		++FrameCount;
	}
	TestTrue(FString::Printf(TEXT("Low kommt nach hoechstens %d Bildern, gemessen %d"), Tight->LowMaxFrameCount, FrameCount), FrameCount <= Tight->LowMaxFrameCount);
	TestTrue(TEXT("Normal ging vor"), FrameCount > 1);

	// Immediate wartet nie, auch nicht ohne Budget.
	Received.Reset();
	for (int32 Number = 0; Number < PerPriority; ++Number)
	{
		Bus.BroadcastStructQueued(SLTags::Event_Character_Switched, MakeNumber(Number));
	}
	Bus.DispatchQueued();
	TestEqual(TEXT("Immediate ueberzieht das Budget"),
		Received.FilterByPredicate([](const TPair<FGameplayTag, int32>& Event) { return Event.Key == SLTags::Event_Character_Switched; }).Num(), PerPriority);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEventFrameBudgetTest, "SL.Core.005.FrameBudget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEventFrameBudgetTest::RunTest(const FString& Parameters)
{
	using namespace SLEventTests;
	constexpr int32 EventCount = 5000;
	constexpr int32 RunCount = 5;

	const FSLTestGame Game;
	USLEventBus& Bus = *USLEventBus::Get(Game.GetWorld());
	const TStrongObjectPtr<USLTestListener> Owner(NewObject<USLTestListener>());
	int32 ReceivedCount = 0;
	Bus.Subscribe(SLTags::Event_Mission_StateChanged, FSLEventDelegate::CreateWeakLambda(Owner.Get(), [&ReceivedCount](FGameplayTag, const FInstancedStruct&)
	{
		++ReceivedCount;
	}));

	// Andere Programme können ein einzelnes Bild stören, verlängern also nur. Darum zählt der beste Lauf.
	const FInstancedStruct Payload = FInstancedStruct::Make(MakeNumber(1));
	double BestMaxMs = MAX_dbl;
	double BestSendUs = MAX_dbl;
	int32 BestFrameCount = 0;
	for (int32 Run = 0; Run < RunCount; ++Run)
	{
		Bus.UsePolicy(*MakePolicy(GetDefault<USLEventPolicy>()->FrameBudgetMs));
		ReceivedCount = 0;
		const double StartSec = FPlatformTime::Seconds();
		for (int32 Index = 0; Index < EventCount; ++Index)
		{
			Bus.BroadcastQueued(SLTags::Event_Mission_StateChanged, Payload);
		}
		BestSendUs = FMath::Min(BestSendUs, (FPlatformTime::Seconds() - StartSec) * 1e6 / EventCount);

		double MaxMs = 0.0;
		int32 FrameCount = 0;
		while (Bus.GetQueue().GetWaitingCount() > 0 && FrameCount < EventCount)
		{
			Bus.DispatchQueued();
			MaxMs = FMath::Max(MaxMs, Bus.GetQueue().GetLastPumpMs());
			++FrameCount;
		}
		TestEqual(TEXT("Alle kommen an"), ReceivedCount, EventCount);
		if (MaxMs < BestMaxMs)
		{
			BestMaxMs = MaxMs;
			BestFrameCount = FrameCount;
		}
	}

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("FrameBudget"));
	Log.AddRange(TEXT("Laengstes Verteilen je Bild"), BestMaxMs, TEXT("ms"), 0.0, 0.15);
	Log.AddRange(TEXT("Einreihen je Ereignis"), BestSendUs, TEXT("us"), 0.0, 1.0);

	// 5.000 je Sekunde bei 60 Bildern sind 84 je Bild. Mindestens so viele müssen ins Budget passen.
	Log.AddRange(TEXT("Verteilt je Bild"), static_cast<double>(EventCount) / FMath::Max(1, BestFrameCount), TEXT("Ereignisse"), 84.0, EventCount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEventNoLossTest, "SL.Core.005.NoLoss",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEventNoLossTest::RunTest(const FString& Parameters)
{
	using namespace SLEventTests;
	constexpr int32 ThreadCount = 4;
	constexpr int32 PerThread = 25000;

	const FSLTestGame Game;
	USLEventBus& Bus = *USLEventBus::Get(Game.GetWorld());
	Bus.UsePolicy(*MakePolicy(PlentyMs));
	const TStrongObjectPtr<USLTestListener> Owner(NewObject<USLTestListener>());
	int32 ReceivedCount = 0;
	int32 WrongOrderCount = 0;
	int32 WrongThreadCount = 0;
	int32 LastNumber[ThreadCount] = {};
	Bus.Subscribe(SLTags::Event_Mission_StateChanged, FSLEventDelegate::CreateWeakLambda(Owner.Get(), [&](FGameplayTag, const FInstancedStruct& Payload)
	{
		++ReceivedCount;
		WrongThreadCount += IsInGameThread() ? 0 : 1;
		const int32 Number = Payload.Get<FSLHourPayload>().Hour;
		int32& Last = LastNumber[Number / PerThread];
		WrongOrderCount += Number % PerThread + 1 == ++Last ? 0 : 1;
	}));

	TArray<UE::Tasks::FTask> Tasks;
	for (int32 Thread = 0; Thread < ThreadCount; ++Thread)
	{
		Tasks.Add(UE::Tasks::Launch(UE_SOURCE_LOCATION, [&Bus, Thread]()
		{
			for (int32 Index = 0; Index < PerThread; ++Index)
			{
				Bus.BroadcastStructQueued(SLTags::Event_Mission_StateChanged, MakeNumber(Thread * PerThread + Index));
			}
		}));
	}

	// Verteilen, während die anderen noch senden. Genau dabei gingen Ereignisse verloren, wenn etwas nicht stimmt.
	const double EndSec = FPlatformTime::Seconds() + 30.0;
	while (Tasks.ContainsByPredicate([](const UE::Tasks::FTask& Task) { return !Task.IsCompleted(); }) && FPlatformTime::Seconds() < EndSec)
	{
		Bus.DispatchQueued();
		FPlatformProcess::Sleep(0.0f);
	}
	for (UE::Tasks::FTask& Task : Tasks)
	{
		Task.Wait();
	}
	Bus.DispatchQueued();

	TestEqual(TEXT("Zugestellt"), ReceivedCount, ThreadCount * PerThread);
	TestEqual(TEXT("Nichts wartet mehr"), Bus.GetQueue().GetWaitingCount(), 0);
	TestEqual(TEXT("Reihenfolge je Thread verletzt"), WrongOrderCount, 0);
	TestEqual(TEXT("Zugestellt ausserhalb des Game Threads"), WrongThreadCount, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEventCoalesceTest, "SL.Core.005.Coalesce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEventCoalesceTest::RunTest(const FString& Parameters)
{
	using namespace SLEventTests;
	constexpr int32 ImpactCount = 60;
	constexpr int32 StrongestIndex = 37;

	const FSLTestGame Game;
	USLEventBus& Bus = *USLEventBus::Get(Game.GetWorld());
	Bus.UsePolicy(*MakePolicy(PlentyMs));
	AActor* const Car = Game.GetWorld()->SpawnActor<AActor>();
	AActor* const OtherCar = Game.GetWorld()->SpawnActor<AActor>();
	const TStrongObjectPtr<USLTestListener> Listener(NewObject<USLTestListener>());
	Bus.Subscribe(SLTags::Event_Vehicle_Impact, ToListener(Listener));
	Bus.Subscribe(SLTags::Event_Crime_Committed, ToListener(Listener));

	const double StartSec = FPlatformTime::Seconds();
	for (int32 Index = 0; Index < ImpactCount; ++Index)
	{
		Bus.BroadcastStructQueued(SLTags::Event_Vehicle_Impact, MakeHit(Car, FVector(Index, 0.0, 0.0), Index == StrongestIndex ? 90.0 : Index));
	}
	Bus.BroadcastStructQueued(SLTags::Event_Vehicle_Impact, MakeHit(OtherCar, FVector::ZeroVector, 5.0));
	Bus.DispatchQueued(StartSec + 0.05);
	TestEqual(TEXT("Nach 0,05 s sammelt der Bus noch"), Listener->Hits.Num(), 0);

	Bus.DispatchQueued(GetLaterSec());
	const TArray<FSLHitInfo> CarHits = Listener->Hits.FilterByPredicate([Car](const FSLHitInfo& Hit) { return Hit.Instigator == Car; });
	TestEqual(TEXT("Zustellungen fuer das Auto"), CarHits.Num(), 1);
	TestEqual(TEXT("Hoechster Schaden"), CarHits.IsEmpty() ? 0.0f : CarHits[0].Damage, 90.0f);
	TestEqual(TEXT("Das andere Auto zaehlt fuer sich"), Listener->Hits.Num(), 2);
	TestEqual(TEXT("Nichts wartet mehr"), Bus.GetQueue().GetWaitingCount(), 0);

	// Ohne Verursacher ist unklar, was zusammengehört.
	Listener->Hits.Reset();
	Bus.BroadcastStructQueued(SLTags::Event_Vehicle_Impact, MakeHit(nullptr, FVector::ZeroVector, 1.0));
	Bus.BroadcastStructQueued(SLTags::Event_Vehicle_Impact, MakeHit(nullptr, FVector::ZeroVector, 2.0));
	Bus.DispatchQueued();
	TestEqual(TEXT("Ohne Verursacher einzeln"), Listener->Hits.Num(), 2);

	// Taten kommen einzeln an, auch wenn jemand sie falsch einträgt.
	USLEventPolicy* const Wrong = MakePolicy(PlentyMs);
	for (FSLEventRule& Rule : Wrong->Rules)
	{
		Rule.CoalesceSec = Rule.Tag == SLTags::Event_Crime_Committed ? 1.0f : Rule.CoalesceSec;
	}
	Bus.UsePolicy(*Wrong);
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Bus.BroadcastStructQueued(SLTags::Event_Crime_Committed, FSLCrimeEvent());
	}
	Bus.DispatchQueued();
	TestEqual(TEXT("Taten nie zusammengefasst"), Listener->Crimes.Num(), 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEventRadiusFilterTest, "SL.Core.005.RadiusFilter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEventRadiusFilterTest::RunTest(const FString& Parameters)
{
	using namespace SLEventTests;
	constexpr double RadiusCm = 5000.0;

	const FSLTestGame Game;
	USLEventBus& Bus = *USLEventBus::Get(Game.GetWorld());
	Bus.UsePolicy(*MakePolicy(PlentyMs));
	const TStrongObjectPtr<USLTestListener> Near(NewObject<USLTestListener>());
	const TStrongObjectPtr<USLTestListener> Far(NewObject<USLTestListener>());
	Bus.SubscribeFiltered(SLTags::Event_Damage_Applied, FSLEventFilter::At(FVector(1000.0, 0.0, 0.0), RadiusCm), ToListener(Near));
	Bus.SubscribeFiltered(SLTags::Event_Damage_Applied, FSLEventFilter::At(FVector(6000.0, 0.0, 0.0), RadiusCm), ToListener(Far));

	Bus.BroadcastStruct(SLTags::Event_Damage_Applied, MakeHit(nullptr, FVector::ZeroVector, 1.0));
	TestEqual(TEXT("In 10 m, sofort"), Near->CallCount, 1);
	TestEqual(TEXT("In 60 m, sofort"), Far->CallCount, 0);

	Bus.BroadcastStructQueued(SLTags::Event_Damage_Applied, MakeHit(nullptr, FVector::ZeroVector, 1.0));
	Bus.DispatchQueued();
	TestEqual(TEXT("In 10 m, eingereiht"), Near->CallCount, 2);
	TestEqual(TEXT("In 60 m, eingereiht"), Far->CallCount, 0);

	// Der angegebene Ort geht vor, ohne Ort hören alle zu.
	Bus.BroadcastStructQueued(SLTags::Event_Damage_Applied, MakeNumber(1), FVector(9000.0, 0.0, 0.0));
	Bus.DispatchQueued();
	TestEqual(TEXT("Angegebener Ort, fern"), Near->CallCount, 2);
	TestEqual(TEXT("Angegebener Ort, nah"), Far->CallCount, 1);
	Bus.BroadcastStruct(SLTags::Event_Damage_Applied, MakeNumber(1));
	TestEqual(TEXT("Ohne Ort hoeren alle"), Near->CallCount + Far->CallCount, 5);

	// Kosten eines Empfängers außerhalb des Radius: 1.000 davon gegen einen Kanal ohne sie.
	constexpr int32 FarCount = 1000;
	constexpr int32 SendCount = 200;
	for (int32 Index = 0; Index < FarCount; ++Index)
	{
		Bus.SubscribeFiltered(SLTags::Event_Wanted_LevelChanged, FSLEventFilter::At(FVector(6000.0 + Index, 0.0, 0.0), RadiusCm), ToListener(Far));
	}
	const FInstancedStruct Payload = FInstancedStruct::Make(MakeHit(nullptr, FVector::ZeroVector, 1.0));
	const auto MeasureUs = [&Bus, &Payload](const FGameplayTag& Tag)
	{
		double BestSec = MAX_dbl;
		for (int32 Run = 0; Run < 5; ++Run)
		{
			const double StartSec = FPlatformTime::Seconds();
			for (int32 Index = 0; Index < SendCount; ++Index)
			{
				Bus.Broadcast(Tag, Payload);
			}
			BestSec = FMath::Min(BestSec, FPlatformTime::Seconds() - StartSec);
		}
		return BestSec * 1e6 / SendCount;
	};
	const double EmptyUs = MeasureUs(SLTags::Event_Money_Changed);
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("RadiusFilter"));
	Log.AddRange(TEXT("Empfaenger ausserhalb des Radius"), (MeasureUs(SLTags::Event_Wanted_LevelChanged) - EmptyUs) / FarCount, TEXT("us"), 0.0, 0.05);
	TestEqual(TEXT("Keiner davon wurde gerufen"), Far->CallCount, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEventLogRingTest, "SL.Core.005.LogRing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEventLogRingTest::RunTest(const FString& Parameters)
{
	using namespace SLEventTests;
	constexpr int32 EventCount = 12000;
	constexpr int32 Capacity = 10000;

	const FSLTestGame Game;
	USLEventBus& Bus = *USLEventBus::Get(Game.GetWorld());
	Bus.UsePolicy(*MakePolicy(PlentyMs));

	// Sofort und eingereiht im Wechsel, beides gehört ins Protokoll.
	for (int32 Number = 0; Number < EventCount; ++Number)
	{
		if (Number % 2 == 0)
		{
			Bus.BroadcastStruct(SLTags::Event_Time_HourChanged, MakeNumber(Number));
		}
		else
		{
			Bus.BroadcastStructQueued(SLTags::Event_Time_HourChanged, MakeNumber(Number));
			Bus.DispatchQueued();
		}
	}
	TestEqual(TEXT("Eintraege"), Bus.GetLog().Num(), Capacity);
	int32 Expected = EventCount - Capacity;
	bool bComplete = true;
	Bus.GetLog().Visit([&Expected, &bComplete](FSLEventEnvelope& Event)
	{
		bComplete &= Event.Payload.Get<FSLHourPayload>().Hour == Expected++;
	});
	TestTrue(TEXT("Genau die letzten 10.000 in richtiger Reihenfolge"), bComplete);

	const FString Folder = FPaths::ProjectSavedDir() / TEXT("SLTestEvents");
	IFileManager::Get().DeleteDirectory(*Folder, /*RequireExists*/ false, /*Tree*/ true);
	const FString File = Bus.GetLog().ExportCsv(Folder);
	TArray<FString> Lines;
	TestTrue(TEXT("CSV lesbar"), FFileHelper::LoadFileToStringArray(Lines, *File));
	TestTrue(TEXT("CSV hat eine Zeile je Ereignis"), Lines.Num() >= Capacity + 1);
	TestTrue(TEXT("Payload steht in der CSV"), Lines.Num() > 1 && Lines[1].Contains(TEXT("Hour=2000")));
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("LogRing"));
	Log.AddRange(TEXT("CSV-Datei"), IFileManager::Get().FileSize(*File) / 1048576.0, TEXT("MB"), 0.01, 20.0);
	IFileManager::Get().DeleteDirectory(*Folder, /*RequireExists*/ false, /*Tree*/ true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEventSafetyTest, "SL.Core.005.Safety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEventSafetyTest::RunTest(const FString& Parameters)
{
	using namespace SLEventTests;

	const FSLTestGame Game;
	USLEventBus& Bus = *USLEventBus::Get(Game.GetWorld());
	USLEventPolicy* const Policy = MakePolicy(PlentyMs);
	Bus.UsePolicy(*Policy);
	const TStrongObjectPtr<USLTestListener> Listener(NewObject<USLTestListener>());
	Bus.Subscribe(SLTags::Event_Damage_Applied, ToListener(Listener));

	// Der Verursacher ist beim Zustellen schon weg, das Ziel lebt noch.
	AActor* const Lost = Game.GetWorld()->SpawnActor<AActor>();
	AActor* const Alive = Game.GetWorld()->SpawnActor<AActor>();
	FSLHitInfo Hit = MakeHit(Lost, FVector::ZeroVector, 3.0);
	Hit.Target = Alive;
	Bus.BroadcastStructQueued(SLTags::Event_Damage_Applied, Hit);
	Game.GetWorld()->DestroyActor(Lost);
	Bus.DispatchQueued();
	TestEqual(TEXT("Das Ereignis kommt trotzdem an"), Listener->Hits.Num(), 1);
	if (!Listener->Hits.IsEmpty())
	{
		TestTrue(TEXT("Zerstoerter Actor ist leer"), Listener->Hits[0].Instigator == nullptr);
		TestTrue(TEXT("Lebender Actor bleibt"), Listener->Hits[0].Target == Alive);
	}

	// Ein Empfänger, der sein eigenes Ereignis wieder auslöst: einmal sofort, einmal eingereiht.
	AddExpectedMessagePlain(TEXT("Mehr als 8 Ereignisse haben einander ausgeloest"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 2);
	int32 LoopCount = 0;
	Bus.Subscribe(SLTags::Event_Money_Changed, FSLEventDelegate::CreateWeakLambda(Listener.Get(), [&Bus, &LoopCount](FGameplayTag Tag, const FInstancedStruct& Payload)
	{
		++LoopCount;
		Bus.Broadcast(Tag, Payload);
	}));
	Bus.BroadcastStruct(SLTags::Event_Money_Changed, MakeNumber(1));
	TestEqual(TEXT("Glieder der Kette, sofort"), LoopCount, Policy->MaxChainCount);

	int32 QueuedLoopCount = 0;
	Bus.Subscribe(SLTags::Event_Wanted_LevelChanged, FSLEventDelegate::CreateWeakLambda(Listener.Get(), [&Bus, &QueuedLoopCount](FGameplayTag Tag, const FInstancedStruct& Payload)
	{
		++QueuedLoopCount;
		Bus.BroadcastQueued(Tag, Payload);
	}));
	Bus.BroadcastStructQueued(SLTags::Event_Wanted_LevelChanged, MakeNumber(1));
	for (int32 Frame = 0; Frame < 20; ++Frame)
	{
		Bus.DispatchQueued();
	}
	TestEqual(TEXT("Glieder der Kette, eingereiht"), QueuedLoopCount, Policy->MaxChainCount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEventPolicyTest, "SL.Core.005.Policy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEventPolicyTest::RunTest(const FString& Parameters)
{
	const FSLTestGame Game;
	const USLEventPolicy& Policy = USLEventBus::Get(Game.GetWorld())->GetPolicy();
	const auto FindRule = [&Policy](const FGameplayTag& Tag)
	{
		return Policy.Rules.FindByPredicate([&Tag](const FSLEventRule& Rule) { return Rule.Tag == Tag; });
	};

	// Jeder native Tag unter SL.Event ohne eigene Unter-Tags ist ein Ereignis und braucht eine Zeile.
	UGameplayTagsManager& Manager = UGameplayTagsManager::Get();
	FGameplayTagContainer Tags = Manager.RequestGameplayTagChildren(Manager.RequestGameplayTag(TEXT("SL.Event")));
	int32 EventCount = 0;
	for (const FGameplayTag& Tag : Tags)
	{
		if (Manager.RequestGameplayTagChildren(Tag).IsEmpty())
		{
			++EventCount;
			TestTrue(FString::Printf(TEXT("%s hat eine Zeile"), *Tag.ToString()), FindRule(Tag) != nullptr);
		}
	}
	TestTrue(TEXT("Alle 14 Ereignisse aus Master 4.3 sind registriert"), EventCount >= 14);

	for (const FSLEventRule& Rule : Policy.Rules)
	{
		TestTrue(FString::Printf(TEXT("%s wird nicht zusammengefasst"), *Rule.Tag.ToString()), !USLEventPolicy::IsCrime(Rule.Tag) || Rule.CoalesceSec <= 0.0f);
	}
	const FSLEventRule* const Impact = FindRule(SLTags::Event_Vehicle_Impact);
	TestTrue(TEXT("Aufpralle werden 0,1 s lang gesammelt"), Impact != nullptr && FMath::IsNearlyEqual(Impact->CoalesceSec, 0.1f));
	return true;
}

#endif
