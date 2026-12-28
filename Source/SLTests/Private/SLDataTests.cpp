// Tests für Modul 006 (Datenmodell). Start über Tools/Test.ps1 -Filter SL.Core.006

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Data/SLAssetManager.h"
#include "Data/SLCharacterDef.h"
#include "Data/SLDataRegistry.h"
#include "Data/SLDefinitionIndex.h"
#include "Data/SLIdRules.h"
#include "Data/SLItemDef.h"
#include "Data/SLMissionDef.h"
#include "Data/SLRegionDef.h"
#include "Data/SLShopDef.h"
#include "Data/SLVehicleDef.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/DataValidation.h"
#include "SLAssetWriter.h"
#include "SLCsvImporter.h"
#include "SLDefinitionValidator.h"
#include "SLSkyDef.h"
#include "SLTestContent.h"
#include "SLTestGame.h"

namespace SLDataTests
{
	/** Danach gilt ein Ladevorgang als hängengeblieben. */
	constexpr double LoadTimeoutSec = 30.0;

	/** Gemeinsamer Zustand für Tests über mehrere Frames. */
	struct FLoadState
	{
		// Reihenfolge ist wichtig: Das Spiel wird vor den Dateien abgebaut und hält dann nichts mehr fest.
		FSLTestContent Content;
		FSLTestGame Game;

		TArray<FName> Ids;
		FSLDataHandle Handle;
		double StartTime = 0.0;
		double LastTime = 0.0;
		double LongestFrameMs = 0.0;
		int32 FrameCount = 0;
		int32 CallbackCount = 0;
		bool bAllLoaded = false;

		USLDataRegistry* GetRegistry() const { return USLDataRegistry::Get(Game.GetWorld()); }

		/** Legt gültige Fahrzeuge an und meldet sie bei der Registry an. */
		void AddVehicles(int32 Count, bool bSave);

		void StartLoading();
	};

	void FillVehicle(USLVehicleDef& Vehicle, FName Id)
	{
		Vehicle.Id = Id;
		Vehicle.DisplayName = FText::FromString(TEXT("Testfahrzeug"));
		Vehicle.MassKg = 1500.0f;
	}

	void FLoadState::AddVehicles(int32 Count, bool bSave)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FName Id(*FString::Printf(TEXT("Vehicle.Test%03d"), Index));
			const FString PackageName = FSLTestContent::GetFolder() / FSLIdRules::MakeAssetName(Id);
			USLVehicleDef* const Vehicle = CastChecked<USLVehicleDef>(FSLAssetWriter::Create(PackageName, USLVehicleDef::StaticClass()));
			FillVehicle(*Vehicle, Id);
			if (bSave)
			{
				FSLAssetWriter::Save(*Vehicle);
			}
			GetRegistry()->AddDefinition(Vehicle->GetPrimaryAssetId(), FSoftObjectPath(Vehicle));
			Ids.Add(Id);
		}
	}

	void FLoadState::StartLoading()
	{
		StartTime = FPlatformTime::Seconds();
		LastTime = StartTime;
		Handle = GetRegistry()->LoadAsync(Ids, FSLDataLoaded::CreateLambda([this](bool bInAllLoaded)
		{
			++CallbackCount;
			bAllLoaded = bInAllLoaded;
		}));
	}

	TArray<FString> GetValidationErrors(const UObject& Object)
	{
		FDataValidationContext Context;
		Object.IsDataValid(Context);
		TArray<FText> Warnings;
		TArray<FText> Errors;
		Context.SplitIssues(Warnings, Errors);

		TArray<FString> Result;
		for (const FText& Error : Errors)
		{
			Result.Add(Error.ToString());
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLUniqueIdsTest,
	"SL.Core.006.UniqueIds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLUniqueIdsTest::RunTest(const FString& Parameters)
{
	const FSLTestContent Content;
	const auto CreateItem = [](const TCHAR* AssetName, const TCHAR* Id)
	{
		USLItemDef* const Item = CastChecked<USLItemDef>(FSLAssetWriter::Create(FSLTestContent::GetFolder() / AssetName, USLItemDef::StaticClass()));
		Item->Id = FName(Id);
		return Item;
	};
	const USLItemDef* const First = CreateItem(TEXT("DA_Item_First"), TEXT("Item.TestTwice"));
	const USLItemDef* const Second = CreateItem(TEXT("DA_Item_Second"), TEXT("Item.TestTwice"));
	const USLItemDef* const Single = CreateItem(TEXT("DA_Item_Single"), TEXT("Item.TestOnce"));

	USLDefinitionValidator* const Validator = NewObject<USLDefinitionValidator>();
	for (const USLItemDef* const Item : { First, Second })
	{
		const FString Report = FString::Join(Validator->FindProblems(*Item), TEXT(" "));
		TestTrue(TEXT("Meldung nennt den ersten Pfad"), Report.Contains(First->GetPathName()));
		TestTrue(TEXT("Meldung nennt den zweiten Pfad"), Report.Contains(Second->GetPathName()));
	}
	TestEqual(TEXT("Eine einmalige ID ist in Ordnung"), Validator->FindProblems(*Single).Num(), 0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLFindSpeedTest,
	"SL.Core.006.FindSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFindSpeedTest::RunTest(const FString& Parameters)
{
	using namespace SLDataTests;

	const USLAssetManager* const Manager = USLAssetManager::GetActive();
	if (!TestNotNull(TEXT("USLAssetManager ist aktiv"), Manager))
	{
		return false;
	}
	for (const UClass* const Class : { USLVehicleDef::StaticClass(), USLCharacterDef::StaticClass(), USLItemDef::StaticClass(), USLMissionDef::StaticClass(), USLShopDef::StaticClass(), USLRegionDef::StaticClass() })
	{
		TestTrue(FString::Printf(TEXT("%s steht in DefaultGame.ini"), *Class->GetName()), Manager->ScansClass(*Class));
	}

	// Verzeichnis mit 10.000 Einträgen: höchstens 300 ms.
	constexpr int32 IndexSize = 10000;
	TArray<FPrimaryAssetId> AssetIds;
	for (int32 Index = 0; Index < IndexSize; ++Index)
	{
		AssetIds.Add(FPrimaryAssetId(FPrimaryAssetType(TEXT("SLItemDef")), FName(*FString::Printf(TEXT("Item.Speed%05d"), Index))));
	}
	const FSoftObjectPath AnyPath(TEXT("/Game/SL/Test/DA_Item_Speed.DA_Item_Speed"));
	FSLDefinitionIndex DefinitionIndex;
	const double IndexStart = FPlatformTime::Seconds();
	for (const FPrimaryAssetId& AssetId : AssetIds)
	{
		DefinitionIndex.Add(AssetId, AnyPath);
	}
	const double IndexMs = (FPlatformTime::Seconds() - IndexStart) * 1000.0;
	AddInfo(FString::Printf(TEXT("10.000 Definitionen indexiert: %.2f ms"), IndexMs));
	TestEqual(TEXT("Alle Eintraege im Verzeichnis"), DefinitionIndex.Num(), IndexSize);
	TestTrue(TEXT("Verzeichnis in 300 ms"), IndexMs <= 300.0);

	const TSharedRef<FLoadState> State = MakeShared<FLoadState>();
	State->AddVehicles(100, /*bSave*/ false);
	State->StartLoading();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		if (State->CallbackCount == 0)
		{
			const bool bTimeout = FPlatformTime::Seconds() - State->StartTime > LoadTimeoutSec;
			TestFalse(TEXT("Definitionen rechtzeitig geladen"), bTimeout);
			return bTimeout;
		}
		TestTrue(TEXT("Alle Definitionen geladen"), State->bAllLoaded);

		// Mittel aus 10 Läufen mit je 100.000 Abrufen (Master 6.4).
		constexpr int32 RunCount = 10;
		constexpr int32 LookupCount = 100000;
		const USLDataRegistry* const Registry = State->GetRegistry();
		int32 FoundCount = 0;
		const double Start = FPlatformTime::Seconds();
		for (int32 Lookup = 0; Lookup < RunCount * LookupCount; ++Lookup)
		{
			FoundCount += Registry->Find<USLVehicleDef>(State->Ids[Lookup % State->Ids.Num()]) != nullptr ? 1 : 0;
		}
		const double MeanUs = (FPlatformTime::Seconds() - Start) * 1000000.0 / (RunCount * LookupCount);
		AddInfo(FString::Printf(TEXT("Abruf per ID: Mittel %.3f us"), MeanUs));
		TestEqual(TEXT("Jeder Abruf findet die Definition"), FoundCount, RunCount * LookupCount);
		TestTrue(TEXT("Mittel hoechstens 1 us"), MeanUs <= 1.0);
		return true;
	}));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLAsyncLoadHitchTest,
	"SL.Core.006.AsyncLoadHitch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLAsyncLoadHitchTest::RunTest(const FString& Parameters)
{
	using namespace SLDataTests;

	const TSharedRef<FLoadState> State = MakeShared<FLoadState>();
	State->AddVehicles(50, /*bSave*/ true);
	State->Content.Unload();
	TestEqual(TEXT("Vor dem Laden liegt nichts im Speicher"), State->Content.CountLoaded(), 0);

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		if (State->StartTime == 0.0)
		{
			// Erst hier starten, sonst zählt das Anlegen der Dateien zum ersten Frame.
			State->StartLoading();
			return false;
		}

		// Ohne die Wartezeit der Bildratenbegrenzung, die im Hintergrund sehr lang ist.
		const double Now = FPlatformTime::Seconds();
		State->LongestFrameMs = FMath::Max(State->LongestFrameMs, (Now - State->LastTime - FApp::GetIdleTime()) * 1000.0);
		State->LastTime = Now;
		++State->FrameCount;

		if (State->CallbackCount == 0)
		{
			const bool bTimeout = Now - State->StartTime > LoadTimeoutSec;
			TestFalse(TEXT("50 Assets rechtzeitig geladen"), bTimeout);
			return bTimeout;
		}

		USLDataRegistry* const Registry = State->GetRegistry();
		int32 FoundCount = 0;
		for (const FName Id : State->Ids)
		{
			const USLVehicleDef* const Vehicle = Registry->Find<USLVehicleDef>(Id);
			FoundCount += Vehicle != nullptr && Vehicle->MassKg == 1500.0f ? 1 : 0;
		}
		AddInfo(FString::Printf(TEXT("50 Assets in %d Frames, laengster Frame %.2f ms"), State->FrameCount, State->LongestFrameMs));
		TestTrue(TEXT("Der Rueckruf meldet Erfolg"), State->bAllLoaded);
		TestEqual(TEXT("Der Rueckruf kommt genau einmal"), State->CallbackCount, 1);
		TestEqual(TEXT("Alle 50 mit richtigen Werten gefunden"), FoundCount, 50);
		TestTrue(TEXT("Kein Frame ueber 20 ms"), State->LongestFrameMs < 20.0);

		Registry->Release(State->Handle);
		TestFalse(TEXT("Nach Release ist die Definition nicht mehr geladen"), Registry->IsLoaded(State->Ids[0]));
		return true;
	}));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLRedirectChainTest,
	"SL.Core.006.RedirectChain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRedirectChainTest::RunTest(const FString& Parameters)
{
	const FSoftObjectPath Path(TEXT("/Game/SL/Test/DA_Vehicle_Now.DA_Vehicle_Now"));
	FSLDefinitionIndex DefinitionIndex;
	DefinitionIndex.Add(FPrimaryAssetId(FPrimaryAssetType(TEXT("SLVehicleDef")), TEXT("Vehicle.Now")), Path);
	TMap<FName, FName> Redirects;
	Redirects.Add(TEXT("Vehicle.Old6"), TEXT("Vehicle.Old5"));
	Redirects.Add(TEXT("Vehicle.Old5"), TEXT("Vehicle.Old4"));
	Redirects.Add(TEXT("Vehicle.Old4"), TEXT("Vehicle.Old3"));
	Redirects.Add(TEXT("Vehicle.Old3"), TEXT("Vehicle.Old2"));
	Redirects.Add(TEXT("Vehicle.Old2"), TEXT("Vehicle.Old1"));
	Redirects.Add(TEXT("Vehicle.Old1"), TEXT("Vehicle.Now"));
	Redirects.Add(TEXT("Vehicle.CircleA"), TEXT("Vehicle.CircleB"));
	Redirects.Add(TEXT("Vehicle.CircleB"), TEXT("Vehicle.CircleA"));
	DefinitionIndex.SetRedirects(Redirects);

	const FSLDefinitionIndex::FEntry* const Entry = DefinitionIndex.Find(DefinitionIndex.Resolve(TEXT("Vehicle.Old3")));
	if (TestTrue(TEXT("Nach 3 Umbenennungen gefunden"), Entry != nullptr))
	{
		TestEqual(TEXT("Es ist das aktuelle Asset"), Entry->Path.ToString(), Path.ToString());
	}
	TestEqual(TEXT("5 Umbenennungen sind erlaubt"), DefinitionIndex.Resolve(TEXT("Vehicle.Old5")), FName(TEXT("Vehicle.Now")));
	TestEqual(TEXT("Unbekannte ID"), DefinitionIndex.Resolve(TEXT("Vehicle.Unknown")), FName());

	AddExpectedError(TEXT("endet nach 5 Schritten nicht"), EAutomationExpectedErrorFlags::Contains, 2);
	TestEqual(TEXT("6 Umbenennungen sind zu viel"), DefinitionIndex.Resolve(TEXT("Vehicle.Old6")), FName());
	TestEqual(TEXT("Ein Kreis bricht ab"), DefinitionIndex.Resolve(TEXT("Vehicle.CircleA")), FName());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCsvBadRowTest,
	"SL.Core.006.CsvBadRow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCsvBadRowTest::RunTest(const FString& Parameters)
{
	using namespace SLDataTests;

	// Zeile 1 ist die Kopfzeile, die Daten stehen in Zeile 2 bis 1001.
	constexpr int32 LastLine = 1001;
	constexpr int32 BadLine = 17;
	FString Csv = TEXT("Id;DisplayName;MassKg;ZeroTo100Sec\n");
	for (int32 Line = 2; Line <= LastLine; ++Line)
	{
		Csv += FString::Printf(TEXT("Vehicle.Csv%04d;Auto %d;%s;7,5\n"), Line, Line, Line == BadLine ? TEXT("schwer") : TEXT("1500"));
	}

	const FSLTestContent Content;
	const auto GetPackageName = [](int32 Line) { return FString::Printf(TEXT("%s/DA_Vehicle_Csv%04d"), *FSLTestContent::GetFolder(), Line); };
	USLCsvImporter* const Importer = NewObject<USLCsvImporter>();
	const double Start = FPlatformTime::Seconds();
	const FSLCsvResult Result = Importer->ImportText(Csv, *USLVehicleDef::StaticClass(), FSLTestContent::GetFolder(), ESLCsvMode::Update);
	const double Seconds = FPlatformTime::Seconds() - Start;

	AddInfo(FString::Printf(TEXT("1.000 Zeilen in %.2f s"), Seconds));
	TestTrue(TEXT("Import in hoechstens 10 s"), Seconds <= 10.0);
	TestEqual(TEXT("999 Zeilen importiert"), Result.GetImportedCount(), 999);
	if (TestEqual(TEXT("Genau ein Fehler"), Result.Errors.Num(), 1))
	{
		TestEqual(TEXT("Der Fehler nennt Zeile 17"), Result.Errors[0].Line, BadLine);
		TestTrue(TEXT("Der Fehler nennt die Spalte"), Result.Errors[0].Message.Contains(TEXT("MassKg")));
	}
	TestFalse(TEXT("Die fehlerhafte Zeile legt nichts an"), FSLAssetWriter::Exists(GetPackageName(BadLine)));

	const USLVehicleDef* const Vehicle = Cast<USLVehicleDef>(FSLAssetWriter::Load(GetPackageName(LastLine), USLVehicleDef::StaticClass()));
	if (TestNotNull(TEXT("Asset der letzten Zeile"), Vehicle))
	{
		TestEqual(TEXT("Zahl mit Dezimalkomma"), Vehicle->ZeroTo100Sec, 7.5f);
		TestEqual(TEXT("Text"), Vehicle->DisplayName.ToString(), FString(TEXT("Auto 1001")));
	}

	// Zweiter Import: Ein falscher Wert lässt das vorhandene Asset unverändert.
	const FSLCsvResult Second = Importer->ImportText(
		TEXT("Id;MassKg\nVehicle.Csv0002;1800\nVehicle.Csv1001;-5\n"), *USLVehicleDef::StaticClass(), FSLTestContent::GetFolder(), ESLCsvMode::Update);
	TestEqual(TEXT("Eine Zeile aktualisiert"), Second.UpdatedCount, 1);
	TestEqual(TEXT("Eine Zeile abgelehnt"), Second.Errors.Num(), 1);
	if (Vehicle != nullptr)
	{
		TestEqual(TEXT("Das abgelehnte Asset behaelt seinen Wert"), Vehicle->MassKg, 1500.0f);
	}

	// Ein Punkt im Spaltennamen führt in eine Struktur.
	const FSLCsvResult Third = Importer->ImportText(
		TEXT("Id;DisplayName;State.Coverage01;State.Dichte\nSky.Csv;Test;0,25;1\nSky.Bad;Test;1,5;1\n"), *USLSkyDef::StaticClass(), FSLTestContent::GetFolder(), ESLCsvMode::Update);
	TestEqual(TEXT("Ein Himmelsbild importiert"), Third.GetImportedCount(), 1);
	TestEqual(TEXT("Unbekannte Spalte und zu grosser Wert gemeldet"), Third.Errors.Num(), 2);
	const USLSkyDef* const Sky = Cast<USLSkyDef>(FSLAssetWriter::Load(FSLTestContent::GetFolder() / TEXT("DA_Sky_Csv"), USLSkyDef::StaticClass()));
	if (TestNotNull(TEXT("Asset mit Struktur"), Sky))
	{
		TestEqual(TEXT("Wert in der Struktur"), Sky->State.Coverage01, 0.25f);
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLRangeCheckTest,
	"SL.Core.006.RangeCheck",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRangeCheckTest::RunTest(const FString& Parameters)
{
	using namespace SLDataTests;

	USLVehicleDef* const Vehicle = NewObject<USLVehicleDef>();
	FillVehicle(*Vehicle, TEXT("Vehicle.Test"));
	TestEqual(TEXT("1500 kg sind gueltig"), GetValidationErrors(*Vehicle).Num(), 0);

	Vehicle->MassKg = -5.0f;
	FDataValidationContext Context;
	TestTrue(TEXT("-5 kg sind ungueltig"), Vehicle->IsDataValid(Context) == EDataValidationResult::Invalid);
	const TArray<FString> Errors = GetValidationErrors(*Vehicle);
	TestEqual(TEXT("Genau ein Fehler"), Errors.Num(), 1);
	TestTrue(TEXT("Die Meldung nennt das Feld"), FString::Join(Errors, TEXT(" ")).Contains(TEXT("MassKg")));

	Vehicle->MassKg = 1500.0f;
	Vehicle->DisplayName = FText::GetEmpty();
	TestEqual(TEXT("Ein leeres Pflichtfeld ist ungueltig"), GetValidationErrors(*Vehicle).Num(), 1);

	Vehicle->DisplayName = FText::FromString(TEXT("Testfahrzeug"));
	Vehicle->Id = TEXT("Item.Test");
	TestEqual(TEXT("Eine ID aus einem fremden Bereich ist ungueltig"), GetValidationErrors(*Vehicle).Num(), 1);
	return !HasAnyErrors();
}

#endif
