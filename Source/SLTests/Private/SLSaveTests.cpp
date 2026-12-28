// Tests für Modul 004 (Speichern). Start über Tools/Test.ps1 -Filter SL.Core.004

#include "CoreMinimal.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Save/SLSaveFile.h"
#include "Save/SLSaveImage.h"
#include "Save/SLSaveMigration.h"
#include "Save/SLSaveSettings.h"
#include "Save/SLSaveSubsystem.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SLCharacter.h"
#include "SLEntryTestRig.h"
#include "SLEventBus.h"
#include "SLGameplayTags.h"
#include "SLMeasureLog.h"
#include "SLPlaceSaveSubsystem.h"
#include "SLServices.h"
#include "SLTestGame.h"
#include "SLTestListener.h"
#include "SLTestSaveable.h"
#include "SLTestStreaming.h"
#include "SLVehicle.h"
#include "SLVehicleEntryComponent.h"
#include "SLVehicleTestRig.h"
#include "SLWorldClockSubsystem.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SLSaveTests
{
	const TCHAR* const MeasureFolder = TEXT("004_Speichern");
	constexpr double MaxWaitSec = 20.0;

	/** Eigener Ordner, damit kein Test echte Spielstände anfasst. Leer am Anfang und am Ende. */
	class FFolder
	{
	public:
		explicit FFolder(const TCHAR* Name)
			: Path(FPaths::ProjectSavedDir() / TEXT("SLTestSaves") / Name)
		{
			Clear();
		}

		~FFolder() { Clear(); }

		const FString Path;

	private:
		void Clear() const { IFileManager::Get().DeleteDirectory(*Path, /*RequireExists*/ false, /*Tree*/ true); }
	};

	/** Lässt den laufenden Vorgang zu Ende gehen. Tick läuft je Bild mit, z. B. für ein fahrendes Auto. */
	bool WaitUntilIdle(USLSaveSubsystem& Save, TFunctionRef<void()> Tick)
	{
		const double EndSec = FPlatformTime::Seconds() + MaxWaitSec;
		while (Save.IsBusy() && FPlatformTime::Seconds() < EndSec)
		{
			Tick();
			Save.Step();
			FPlatformProcess::Sleep(0.001f);
		}
		return !Save.IsBusy();
	}

	/** Startet einen Vorgang und liefert sein Ergebnis. */
	ESLSaveResult Run(USLSaveSubsystem& Save, bool bSave, const FSLSaveSlot& Slot, TFunctionRef<void()> Tick)
	{
		ESLSaveResult Result = ESLSaveResult::Busy;
		const FSLSaveFinished Finished = FSLSaveFinished::CreateLambda([&Result](ESLSaveResult InResult) { Result = InResult; });
		const ESLSaveResult Started = bSave ? Save.SaveAsync(Slot, Finished) : Save.LoadAsync(Slot, Finished);
		return Started == ESLSaveResult::Ok && WaitUntilIdle(Save, Tick) ? Result : Started == ESLSaveResult::Ok ? ESLSaveResult::Busy : Started;
	}

	ESLSaveResult RunSave(USLSaveSubsystem& Save, const FSLSaveSlot& Slot)
	{
		return Run(Save, true, Slot, []() {});
	}

	ESLSaveResult RunLoad(USLSaveSubsystem& Save, const FSLSaveSlot& Slot)
	{
		return Run(Save, false, Slot, []() {});
	}

	/** Stand mit einem Block, dessen Inhalt nur aus einer Zahl folgt. */
	FSLSaveData MakeData(int32 Seed, int32 ByteCount = 100000)
	{
		FSLSaveData Data;
		Data.Header.Version = USLSaveMigration::FirstVersion;
		Data.Header.Time = FDateTime(2026, 1, 1) + FTimespan::FromMinutes(Seed);
		FSLSaveBlock& Block = Data.Blocks.AddDefaulted_GetRef();
		Block.SaveId = TEXT("Test");
		Block.Version = Seed;
		FRandomStream Random(Seed);
		Block.Bytes.SetNumUninitialized(ByteCount);
		for (uint8& Byte : Block.Bytes)
		{
			Byte = static_cast<uint8>(Random.RandRange(0, 255));
		}
		return Data;
	}

	bool IsSame(const FSLSaveData& Data, int32 Seed)
	{
		const FSLSaveData Wanted = MakeData(Seed);
		return Data.Blocks.Num() == 1 && Data.Blocks[0].Version == Seed && Data.Blocks[0].Bytes == Wanted.Blocks[0].Bytes;
	}

	FSLSaveStore MakeStore(const FFolder& Folder)
	{
		return FSLSaveStore(Folder.Path, 3, 20 * 1024 * 1024);
	}

	/** Ändert ein Byte einer Datei. */
	bool FlipByte(const FString& FileName, double Place01)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *FileName) || Bytes.IsEmpty())
		{
			return false;
		}
		Bytes[FMath::Min(static_cast<int32>(Place01 * Bytes.Num()), Bytes.Num() - 1)] ^= 0x10;
		return FFileHelper::SaveArrayToFile(Bytes, *FileName);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSaveRoundTripTest,
	"SL.Core.004.RoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSaveRoundTripTest::RunTest(const FString& Parameters)
{
	using namespace SLSaveTests;

	constexpr int32 ObjectCount = 500;
	constexpr int32 SaveCount = 100;

	const FFolder Folder(TEXT("RoundTrip"));
	const FSLTestGame Game;
	USLSaveSubsystem* const Save = USLSaveSubsystem::Get(Game.GetWorld());
	if (!TestNotNull(TEXT("Speichersystem"), Save))
	{
		return false;
	}
	Save->UseFolder(Folder.Path);

	TArray<TStrongObjectPtr<USLTestSaveable>> Objects;
	TArray<TStrongObjectPtr<USLTestSaveable>> Originals;
	for (int32 Index = 0; Index < ObjectCount; ++Index)
	{
		USLTestSaveable* const Object = NewObject<USLTestSaveable>();
		Object->SaveId = FName(*FString::Printf(TEXT("Test_%d"), Index));
		Object->Fill(Index);
		Save->RegisterSaveable(*Object, FSLSaveableOptions{ .Version = 1 + Index % 3 });
		Objects.Emplace(Object);
		Originals.Emplace(DuplicateObject<USLTestSaveable>(Object, GetTransientPackage()));
		Originals.Last()->Fill(Index);
		Originals.Last()->Guid = Object->Guid;
	}
	TestTrue(TEXT("500 Objekte speichern"), RunSave(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);
	for (int32 Index = 0; Index < ObjectCount; ++Index)
	{
		Objects[Index]->Fill(Index + ObjectCount);
	}
	TestTrue(TEXT("500 Objekte laden"), RunLoad(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);

	int32 WrongCount = 0;
	for (int32 Index = 0; Index < ObjectCount; ++Index)
	{
		const bool bSame = Objects[Index]->HasSameValues(*Originals[Index]) && Objects[Index]->LoadedVersion == 1 + Index % 3;
		WrongCount += bSame ? 0 : 1;
	}
	TestEqual(TEXT("Objekte mit anderen Werten"), WrongCount, 0);

	// Abnahme: 100 Speichervorgänge hintereinander, danach die Automatik im Wechsel.
	int32 FailedCount = 0;
	for (int32 Index = 0; Index < SaveCount; ++Index)
	{
		FailedCount += RunSave(*Save, FSLSaveSlot::Manual(2)) == ESLSaveResult::Ok ? 0 : 1;
	}
	TestEqual(TEXT("Fehler bei 100 Speichervorgaengen"), FailedCount, 0);
	for (int32 Index = 1; Index <= Save->GetSettings().AutoSlotCount + 1; ++Index)
	{
		TestTrue(TEXT("Automatisch speichern"), RunSave(*Save, FSLSaveSlot::Auto()) == ESLSaveResult::Ok);
	}
	for (int32 Index = 1; Index <= Save->GetSettings().AutoSlotCount; ++Index)
	{
		TestTrue(FString::Printf(TEXT("Automatischer Platz %d ist belegt"), Index), IFileManager::Get().FileExists(*Save->GetStore().GetFileName(FSLSaveSlot::Auto(Index))));
	}
	TestTrue(TEXT("Der vierte automatische Stand ueberschreibt den ersten"), IFileManager::Get().FileExists(*Save->GetStore().GetFileName(FSLSaveSlot::Auto(1), 1)));
	TestFalse(TEXT("Der zweite hat noch keine Sicherung"), IFileManager::Get().FileExists(*Save->GetStore().GetFileName(FSLSaveSlot::Auto(2), 1)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSaveHitchTimeTest,
	"SL.Core.004.HitchTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSaveHitchTimeTest::RunTest(const FString& Parameters)
{
	using namespace SLSaveTests;

	constexpr int32 ObjectCount = 500;
	constexpr double DriveKmh = 60.0;

	const FFolder Folder(TEXT("HitchTime"));
	FSLEntryTestRig Rig(400.0);
	if (!Rig.Spawn(*this, FVector(0.0, -250.0, 0.0)) || !TestTrue(TEXT("Am Steuer"), Rig.EnterNow()))
	{
		return false;
	}
	ASLVehicle& Car = Rig.GetCar();
	USLSaveSubsystem* const Save = USLSaveSubsystem::Get(&Car);
	if (!TestNotNull(TEXT("Speichersystem"), Save))
	{
		return false;
	}
	Save->UseFolder(Folder.Path);
	// Die Testwelt startet nicht von selbst, darum meldet sich der Block für Spieler und Autos hier an.
	Car.GetWorld()->GetSubsystem<USLPlaceSaveSubsystem>()->OnWorldBeginPlay(*Car.GetWorld());
	TArray<TStrongObjectPtr<USLTestSaveable>> Objects;
	for (int32 Index = 0; Index < ObjectCount; ++Index)
	{
		USLTestSaveable* const Object = NewObject<USLTestSaveable>();
		Object->SaveId = FName(*FString::Printf(TEXT("Test_%d"), Index));
		Object->Fill(Index);
		Save->RegisterSaveable(*Object);
		Objects.Emplace(Object);
	}

	// Beschleunigen, dann mitten in der Fahrt speichern.
	TestTrue(TEXT("60 km/h erreicht"), Rig.DriveTo(DriveKmh));
	const double StartSec = FPlatformTime::Seconds();
	const FVector SavedLocation = Car.GetActorLocation();
	const double SavedKmh = FSLVehicleTestRig::GetSpeedKmh(Car);
	TestTrue(TEXT("Speichern waehrend der Fahrt"), Run(*Save, true, FSLSaveSlot::Manual(1), [&Rig]() { Rig.Tick(); }) == ESLSaveResult::Ok);
	const double SaveSec = FPlatformTime::Seconds() - StartSec;
	const double HitchMs = Save->GetLongestStepMs();
	const int64 FileBytes = IFileManager::Get().FileSize(*Save->GetStore().GetFileName(FSLSaveSlot::Manual(1)));

	// Aussteigen und das Auto wegstellen. Laden setzt die Figur wieder ans Steuer, mit dem alten Tempo.
	Rig.GetEntry()->LeaveNow();
	TestFalse(TEXT("Nach dem Aussteigen steuert der Spieler die Figur"), Rig.IsDriving());
	Car.PlaceAt(FVector(-3000.0, 500.0, 0.0), FRotator::ZeroRotator);
	Rig.Run(0.5);
	const double LoadStartSec = FPlatformTime::Seconds();
	TestTrue(TEXT("Laden"), RunLoad(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);
	const double LoadSec = FPlatformTime::Seconds() - LoadStartSec;

	if (TestTrue(TEXT("Der Spieler sitzt nach dem Laden am Steuer"), Rig.IsDriving()))
	{
		// Bis das Einsammeln beginnt, vergeht ein Bild.
		TestTrue(TEXT("Das Auto steht am alten Ort"), FVector::Dist(Car.GetActorLocation(), SavedLocation) < 60.0);
		TestTrue(TEXT("Es faehrt mit dem alten Tempo"), FMath::IsNearlyEqual(FSLVehicleTestRig::GetSpeedKmh(Car), SavedKmh, 1.0));
		// Rollen die Räder nicht schon mit, bremst der Schlupf das Auto sofort.
		Rig.Run(0.3);
		TestTrue(TEXT("Es rollt ohne Ruck weiter"), FSLVehicleTestRig::GetSpeedKmh(Car) > SavedKmh * 0.95);
	}

	// Ein Auto, das es in der Welt nicht mehr gibt, stellt der Spielstand neu auf.
	const FGuid SavedGuid = Car.GetSaveGuid();
	Rig.GetEntry()->LeaveNow();
	UWorld& World = *Car.GetWorld();
	Car.Destroy();
	TestTrue(TEXT("Laden ohne Auto"), RunLoad(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);
	int32 CarCount = 0;
	for (TActorIterator<ASLVehicle> It(&World); It; ++It)
	{
		CarCount += It->GetSaveGuid() == SavedGuid && FVector::Dist(It->GetActorLocation(), SavedLocation) < 60.0 && It->GetController() != nullptr ? 1 : 100;
	}
	TestEqual(TEXT("Genau das alte Auto steht wieder da, mit dem Spieler am Steuer"), CarCount, 1);

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("HitchTime"));
	Log.AddRange(TEXT("Laengster Zusatzstopp"), HitchMs, TEXT("ms"), 0.0, 5.0);
	Log.AddRange(TEXT("Ganzer Vorgang"), SaveSec, TEXT("s"), 0.0, 1.5);
	Log.AddRange(TEXT("Laden"), LoadSec, TEXT("s"), 0.0, 12.0);
	Log.AddRange(TEXT("Dateigroesse"), FileBytes / 1048576.0, TEXT("MB"), 0.0001, 20.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSaveCorruptFileTest,
	"SL.Core.004.CorruptFile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSaveCorruptFileTest::RunTest(const FString& Parameters)
{
	using namespace SLSaveTests;

	AddExpectedMessagePlain(TEXT("CRC-Fehler in"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessagePlain(TEXT("kommt aus Sicherung"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessagePlain(TEXT("war defekt und wird ersetzt"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);

	const FFolder Folder(TEXT("CorruptFile"));
	const FSLSaveStore Store = MakeStore(Folder);
	const FSLSaveSlot Slot = FSLSaveSlot::Manual(1);

	// An jeder Stelle: Kennung, Prüfsumme, Fassung, Kopf, Mitte und letztes Byte.
	double SlowestSec = 0.0;
	for (const double Place01 : { 0.0, 0.00005, 0.0001, 0.0003, 0.5, 1.0 })
	{
		TestTrue(TEXT("Alter Stand"), Store.Write(Slot, MakeData(1)) == ESLSaveResult::Ok);
		TestTrue(TEXT("Neuer Stand"), Store.Write(Slot, MakeData(2)) == ESLSaveResult::Ok);
		TestTrue(TEXT("Byte aendern"), FlipByte(Store.GetFileName(Slot), Place01));

		FSLSaveData Data;
		const double StartSec = FPlatformTime::Seconds();
		TestTrue(FString::Printf(TEXT("Byte bei %.5f: Sicherung geladen"), Place01), Store.Read(Slot, Data) == ESLSaveResult::Restored);
		SlowestSec = FMath::Max(SlowestSec, FPlatformTime::Seconds() - StartSec);
		TestTrue(TEXT("Die Sicherung enthaelt den alten Stand"), IsSame(Data, 1));
		TestTrue(TEXT("Die defekte Datei ist ersetzt"), Store.Read(Slot, Data) == ESLSaveResult::Ok && IsSame(Data, 1));
	}

	// Ein defekter Stand darf beim nächsten Speichern keine Sicherung verdrängen.
	Store.Write(Slot, MakeData(3));
	FlipByte(Store.GetFileName(Slot), 0.5);
	Store.Write(Slot, MakeData(4));
	FlipByte(Store.GetFileName(Slot), 0.5);
	FSLSaveData Data;
	TestTrue(TEXT("Nach zwei Defekten"), Store.Read(Slot, Data) == ESLSaveResult::Restored && IsSame(Data, 1));

	for (int32 Index = 0; Index <= 3; ++Index)
	{
		if (IFileManager::Get().FileExists(*Store.GetFileName(Slot, Index)))
		{
			FlipByte(Store.GetFileName(Slot, Index), 0.7);
		}
	}
	TestTrue(TEXT("Alles defekt"), Store.Read(Slot, Data) == ESLSaveResult::Damaged);
	TestTrue(TEXT("Leerer Platz"), Store.Read(FSLSaveSlot::Manual(9), Data) == ESLSaveResult::NotFound);

	FSLMeasureLog(*this, MeasureFolder, TEXT("CorruptFile")).AddRange(TEXT("Defekt erkennen und ersetzen"), SlowestSec, TEXT("s"), 0.0, 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSavePowerLossTest,
	"SL.Core.004.PowerLoss",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSavePowerLossTest::RunTest(const FString& Parameters)
{
	using namespace SLSaveTests;

	AddExpectedMessagePlain(TEXT("laesst sich nicht umbenennen"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessagePlain(TEXT("kommt aus Sicherung"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);

	const FFolder Folder(TEXT("PowerLoss"));
	const FSLSaveStore Store = MakeStore(Folder);
	const FSLSaveSlot Slot = FSLSaveSlot::Manual(1);
	constexpr int32 BigBytes = 2 * 1024 * 1024;
	for (int32 Seed = 1; Seed <= 5; ++Seed)
	{
		Store.Write(Slot, MakeData(Seed));
	}

	// Verlangt sind 50 %. Zusätzlich an jeder anderen Stelle, auch mitten im Umbenennen.
	FSLSaveData Data;
	TestTrue(TEXT("Abbruch bei 50 %"), Store.Write(Slot, MakeData(6, BigBytes), [](double Share01) { return Share01 < 0.5; }) == ESLSaveResult::WriteFailed);
	TestTrue(TEXT("Nach dem Abbruch ist der alte Stand unveraendert"), Store.Read(Slot, Data) == ESLSaveResult::Ok && IsSame(Data, 5));
	TestTrue(TEXT("Es bleibt nur eine halbe temporaere Datei"), IFileManager::Get().FileExists(*(Folder.Path / TEXT("SL_Slot01.tmp"))));

	for (int32 StopAt = 0; StopAt < 40; ++StopAt)
	{
		int32 CallCount = 0;
		const ESLSaveResult Result = Store.Write(Slot, MakeData(6, BigBytes), [&CallCount, StopAt](double) { return CallCount++ < StopAt; });
		if (Result == ESLSaveResult::Ok)
		{
			TestTrue(TEXT("Es gab mehrere Abbruchstellen"), StopAt > 8);
			break;
		}
		const ESLSaveResult ReadResult = Store.Read(Slot, Data);
		const bool bReadable = ReadResult == ESLSaveResult::Ok || ReadResult == ESLSaveResult::Restored;
		TestTrue(FString::Printf(TEXT("Abbruch an Stelle %d: der alte Stand ist lesbar"), StopAt), bReadable && IsSame(Data, 5));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSaveMigrationTest,
	"SL.Core.004.Migration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSaveMigrationTest::RunTest(const FString& Parameters)
{
	using namespace SLSaveTests;

	AddExpectedMessagePlain(TEXT("Spielstand hat Fassung"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessagePlain(TEXT("laesst sich nicht von Fassung"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessagePlain(TEXT("gehoert zu keinem Modul"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessagePlain(TEXT("fehlgeschlagen"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);

	const FFolder Folder(TEXT("Migration"));
	const FSLTestGame Game;
	USLSaveSubsystem* const Save = USLSaveSubsystem::Get(Game.GetWorld());
	if (!TestNotNull(TEXT("Speichersystem"), Save))
	{
		return false;
	}
	Save->UseFolder(Folder.Path);
	const TStrongObjectPtr<USLTestSaveable> Object(NewObject<USLTestSaveable>());
	Object->Fill(11);
	Save->RegisterSaveable(*Object);
	const int32 OldVersion = Save->GetMigration().GetCurrentVersion();
	TestTrue(TEXT("Alten Stand schreiben"), RunSave(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);

	// Fünf erfundene Fassungen: Der Block heißt erst anders, dann ändert sich viermal die erste Zahl darin.
	USLSaveMigration& Migration = Save->GetMigration();
	Migration.AddStep([](FSLSaveData& Data)
	{
		FSLSaveBlock* const Block = Data.FindBlock(TEXT("Test"));
		if (Block != nullptr)
		{
			Block->SaveId = TEXT("Renamed");
		}
		return Block != nullptr;
	});
	for (int32 Step = 0; Step < USLSaveMigration::MaxAge - 1; ++Step)
	{
		Migration.AddStep([](FSLSaveData& Data)
		{
			FSLSaveBlock* const Block = Data.FindBlock(TEXT("Renamed"));
			if (Block == nullptr)
			{
				return false;
			}
			int32 Count = 0;
			FMemoryReader Reader(Block->Bytes);
			Reader << Count;
			Count = Count * 2 + 1;
			FMemoryWriter Writer(Block->Bytes);
			Writer << Count;
			return !Reader.IsError();
		});
	}
	TestEqual(TEXT("Neue Fassung"), Migration.GetCurrentVersion(), OldVersion + 5);

	Save->UnregisterSaveable(*Object);
	const TStrongObjectPtr<USLTestSaveable> Renamed(NewObject<USLTestSaveable>());
	Renamed->SaveId = TEXT("Renamed");
	Save->RegisterSaveable(*Renamed);
	const double StartSec = FPlatformTime::Seconds();
	TestTrue(TEXT("Stand der Fassung n-5 laden"), RunLoad(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);
	const double UsedSec = FPlatformTime::Seconds() - StartSec;

	int32 Wanted = Object->Count;
	for (int32 Step = 0; Step < USLSaveMigration::MaxAge - 1; ++Step)
	{
		Wanted = Wanted * 2 + 1;
	}
	TestEqual(TEXT("Umgerechnete Zahl"), Renamed->Count, Wanted);
	Renamed->Count = Object->Count;
	TestTrue(TEXT("Alle anderen Werte unveraendert"), Renamed->HasSameValues(*Object));

	// Eine Fassung später ist der Stand zu alt, und ein neuerer Stand passt nicht zu einem alten Spiel.
	Migration.AddStep([](FSLSaveData&) { return true; });
	TestTrue(TEXT("n-6 wird abgelehnt"), RunLoad(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::TooOld);
	const TStrongObjectPtr<USLSaveMigration> OldGame(NewObject<USLSaveMigration>());
	FSLSaveData Newer = MakeData(1);
	Newer.Header.Version = USLSaveMigration::FirstVersion + 1;
	TestTrue(TEXT("Neuere Fassung wird abgelehnt"), OldGame->Run(Newer) == ESLSaveResult::TooNew);
	OldGame->AddStep([](FSLSaveData&) { return false; });
	FSLSaveData Broken = MakeData(1);
	TestTrue(TEXT("Ein gescheiterter Schritt gilt als defekt"), OldGame->Run(Broken) == ESLSaveResult::Damaged);

	FSLMeasureLog(*this, MeasureFolder, TEXT("Migration")).AddRange(TEXT("Laden mit fuenf Schritten"), UsedSec, TEXT("s"), 0.0, 2.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSaveUnknownBlockTest,
	"SL.Core.004.UnknownBlock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSaveUnknownBlockTest::RunTest(const FString& Parameters)
{
	using namespace SLSaveTests;

	AddExpectedMessagePlain(TEXT("Block Test gehoert zu keinem Modul"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	AddExpectedMessagePlain(TEXT("bekannt ist nur"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

	const FFolder Folder(TEXT("UnknownBlock"));
	const FSLTestGame Game;
	USLSaveSubsystem* const Save = USLSaveSubsystem::Get(Game.GetWorld());
	if (!TestNotNull(TEXT("Speichersystem"), Save))
	{
		return false;
	}
	Save->UseFolder(Folder.Path);
	const TStrongObjectPtr<USLTestSaveable> Missing(NewObject<USLTestSaveable>());
	const TStrongObjectPtr<USLTestSaveable> Newer(NewObject<USLTestSaveable>());
	const TStrongObjectPtr<USLTestSaveable> Known(NewObject<USLTestSaveable>());
	Newer->SaveId = TEXT("Newer");
	Known->SaveId = TEXT("Known");
	Known->Fill(5);
	const int32 WantedCount = Known->Count;
	Save->RegisterSaveable(*Missing);
	Save->RegisterSaveable(*Newer, FSLSaveableOptions{ .Version = 2 });
	Save->RegisterSaveable(*Known);
	TestTrue(TEXT("Speichern"), RunSave(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);

	// Ein Modul fehlt, ein anderes ist älter als sein Block.
	Save->UnregisterSaveable(*Missing);
	Save->RegisterSaveable(*Newer, FSLSaveableOptions{ .Version = 1 });
	Newer->Fill(8);
	Known->Fill(9);
	const int32 NewerCount = Newer->Count;
	TestTrue(TEXT("Laden trotz unbekanntem Block"), RunLoad(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);
	TestEqual(TEXT("Der Block mit neuerer Fassung bleibt unberuehrt"), Newer->Count, NewerCount);
	TestEqual(TEXT("Der bekannte Block ist geladen"), Known->Count, WantedCount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSaveWaitWorldTest,
	"SL.Core.004.WaitWorld",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSaveWaitWorldTest::RunTest(const FString& Parameters)
{
	using namespace SLSaveTests;

	constexpr double SaveSec = 1.0;

	const FFolder Folder(TEXT("WaitWorld"));
	FSLEntryTestRig Rig;
	if (!Rig.Spawn(*this, FVector(0.0, -250.0, 0.0)))
	{
		return false;
	}
	UWorld* const World = Rig.GetCar().GetWorld();
	USLSaveSubsystem* const Save = USLSaveSubsystem::Get(World);
	if (!TestNotNull(TEXT("Speichersystem"), Save))
	{
		return false;
	}
	Save->UseFolder(Folder.Path);
	if (!TestTrue(TEXT("Speichern"), RunSave(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok))
	{
		return false;
	}
	const TStrongObjectPtr<USLTestStreaming> Streaming(NewObject<USLTestStreaming>());
	Streaming->TakeOver(*World);

	// Solange die Umgebung fehlt, steht das Spiel. Danach läuft es weiter.
	ESLSaveResult Result = ESLSaveResult::Busy;
	Save->LoadAsync(FSLSaveSlot::Manual(1), FSLSaveFinished::CreateLambda([&Result](ESLSaveResult InResult) { Result = InResult; }));
	const double StartSec = FPlatformTime::Seconds();
	while (FPlatformTime::Seconds() - StartSec < SaveSec)
	{
		Save->Step();
		FPlatformProcess::Sleep(0.001f);
	}
	TestTrue(TEXT("Fordert die Umgebung an"), Streaming->RequestCount > 0);
	TestTrue(TEXT("Wartet auf die Umgebung"), Save->IsBusy() && Result == ESLSaveResult::Busy);
	TestTrue(TEXT("Das Spiel steht so lange still"), UGameplayStatics::IsGamePaused(World));
	Streaming->bReady = true;
	Save->Step();
	TestTrue(TEXT("Fertig, sobald sie da ist"), !Save->IsBusy() && Result == ESLSaveResult::Ok);
	TestFalse(TEXT("Das Spiel laeuft weiter"), UGameplayStatics::IsGamePaused(World));

	// Eine Pause, die jemand anders gesetzt hat, bleibt bestehen.
	UGameplayStatics::SetGamePaused(World, true);
	TestTrue(TEXT("Laden in der Pause"), RunLoad(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);
	TestTrue(TEXT("Das Pausenmenue bleibt offen"), UGameplayStatics::IsGamePaused(World));
	UGameplayStatics::SetGamePaused(World, false);

	// Kommt die Umgebung nie, geht es nach der Frist trotzdem weiter.
	Streaming->bReady = false;
	AddExpectedMessagePlain(TEXT("noch nicht ganz geladen"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const double WaitStartSec = FPlatformTime::Seconds();
	TestTrue(TEXT("Laden ohne Umgebung"), RunLoad(*Save, FSLSaveSlot::Manual(1)) == ESLSaveResult::Ok);
	const double WaitSec = FPlatformTime::Seconds() - WaitStartSec;
	TestTrue(FString::Printf(TEXT("Wartet %.1f s, eingestellt sind %.1f s"), WaitSec, Save->GetSettings().MaxWorldWaitSec), FMath::Abs(WaitSec - Save->GetSettings().MaxWorldWaitSec) < 1.0);
	TestFalse(TEXT("Auch danach laeuft das Spiel"), UGameplayStatics::IsGamePaused(World));
	USLServices::Get(World)->Unregister<ISLStreaming>(Streaming.Get());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSaveRulesTest,
	"SL.Core.004.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLSaveRulesTest::RunTest(const FString& Parameters)
{
	using namespace SLSaveTests;

	AddExpectedMessagePlain(TEXT("abgelehnt"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessagePlain(TEXT("fehlgeschlagen"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessagePlain(TEXT("will einen Zeiger speichern"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 1);

	const FFolder Folder(TEXT("Rules"));
	const FSLTestGame Game;
	USLSaveSubsystem* const Save = USLSaveSubsystem::Get(Game.GetWorld());
	USLEventBus* const Bus = USLEventBus::Get(Game.GetWorld());
	if (!TestNotNull(TEXT("Speichersystem"), Save) || !TestNotNull(TEXT("Ereignisbus"), Bus))
	{
		return false;
	}
	Save->UseFolder(Folder.Path);
	const TStrongObjectPtr<USLTestListener> Listener(NewObject<USLTestListener>());
	Bus->Subscribe(SLTags::Event_Save_Completed, FSLEventDelegate::CreateUObject(Listener.Get(), &USLTestListener::OnEvent));

	// Sperren
	const FSLSaveSlot Slot = FSLSaveSlot::Manual(1);
	TStrongObjectPtr<USLTestSaveable> Owner(NewObject<USLTestSaveable>());
	Save->AddLock(ESLSaveLock::Cinematic, *Owner);
	Save->AddLock(ESLSaveLock::Cinematic, *Owner);
	Save->AddLock(ESLSaveLock::Fall, *Owner);
	TestTrue(TEXT("Gesperrt"), Save->SaveAsync(Slot) == ESLSaveResult::Locked);
	Save->RemoveLock(ESLSaveLock::Cinematic, *Owner);
	TestTrue(TEXT("Der zweite Grund gilt noch"), Save->IsLocked());
	Save->RemoveLock(ESLSaveLock::Fall, *Owner);
	TestFalse(TEXT("Keine Sperre mehr"), Save->IsLocked());

	// Reihenfolge: C vor B vor A, obwohl A zuerst angemeldet ist.
	TArray<FName> LoadOrder;
	TArray<TStrongObjectPtr<USLTestSaveable>> Chain;
	const TArray<FName> Names = { TEXT("A"), TEXT("B"), TEXT("C") };
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		USLTestSaveable* const Object = NewObject<USLTestSaveable>();
		Object->SaveId = Names[Index];
		Object->LoadOrder = &LoadOrder;
		FSLSaveableOptions Options;
		if (Names.IsValidIndex(Index + 1))
		{
			Options.After.Add(Names[Index + 1]);
		}
		Save->RegisterSaveable(*Object, Options);
		Chain.Emplace(Object);
	}
	TestTrue(TEXT("Speichern"), Save->SaveAsync(Slot) == ESLSaveResult::Ok);
	TestTrue(TEXT("Nur ein Vorgang zugleich"), Save->SaveAsync(FSLSaveSlot::Manual(2)) == ESLSaveResult::Busy && Save->LoadAsync(Slot) == ESLSaveResult::Busy);
	TestTrue(TEXT("Fertig"), WaitUntilIdle(*Save, []() {}));
	TestEqual(TEXT("Genau ein Ereignis Save.Completed"), Listener->CallCount, 1);
	TestTrue(TEXT("Laden"), RunLoad(*Save, Slot) == ESLSaveResult::Ok);
	TestTrue(TEXT("Erst C, dann B, dann A"), LoadOrder == TArray<FName>({ TEXT("C"), TEXT("B"), TEXT("A") }));
	TestEqual(TEXT("Laden sendet kein Ereignis"), Listener->CallCount, 1);

	// Zeiger und falsche Plätze
	Chain[0]->bWritePointer = true;
	TestTrue(TEXT("Ein Zeiger verhindert den ganzen Stand"), RunSave(*Save, Slot) == ESLSaveResult::BadBlock);
	TestTrue(TEXT("Der alte Stand ist noch da"), RunLoad(*Save, Slot) == ESLSaveResult::Ok);
	TestTrue(TEXT("Platz 0 und 11 gibt es nicht"), RunSave(*Save, FSLSaveSlot::Manual(0)) == ESLSaveResult::NotFound && RunSave(*Save, FSLSaveSlot::Manual(11)) == ESLSaveResult::NotFound);
	TestTrue(TEXT("Leerer Platz"), RunLoad(*Save, FSLSaveSlot::Manual(7)) == ESLSaveResult::NotFound);

	// Uhr: Sie geht nach dem Laden genau dort weiter, auch rückwärts.
	Chain[0]->bWritePointer = false;
	USLWorldClockSubsystem* const Clock = Game.GetWorld()->GetSubsystem<USLWorldClockSubsystem>();
	Clock->OnWorldBeginPlay(*Game.GetWorld());
	Clock->AdvanceHours(5.2);
	const double SavedHours = Clock->GetTotalGameHours();
	RunSave(*Save, Slot);
	Clock->AdvanceHours(30.0);
	RunLoad(*Save, Slot);
	TestTrue(TEXT("Dieselbe Uhrzeit auf den Bruchteil genau"), Clock->GetTotalGameHours() == SavedHours);

	// Vorschaubild: eine 2560 x 1440 große Fläche mit heller rechter Hälfte.
	TArray<FColor> Screen;
	Screen.Init(FColor(10, 20, 30), 2560 * 1440);
	for (int32 Index = 0; Index < Screen.Num(); ++Index)
	{
		Screen[Index] = Index % 2560 >= 1280 ? FColor(200, 150, 100) : Screen[Index];
	}
	FSLSaveData Picture = MakeData(1);
	Picture.Header.Preview = FSLSaveImage::Shrink(Screen.GetData(), PF_B8G8R8A8, FIntPoint(2560, 1440), 2560);
	TestEqual(TEXT("Bildpunkte im Vorschaubild"), Picture.Header.Preview.Num(), 512 * 288);
	FSLSaveHeader Header;
	TestTrue(TEXT("Kopf mit Bild lesen"), FSLSaveFile::DecodeHeader(FSLSaveFile::Encode(Picture), Header) && Header.Preview == Picture.Header.Preview);
	TestTrue(TEXT("Links dunkel, rechts hell"), Header.Preview.Num() > 511 && Header.Preview[0] == FColor(10, 20, 30) && Header.Preview[511] == FColor(200, 150, 100));
	return true;
}

#endif
