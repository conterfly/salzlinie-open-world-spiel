// Tests für Modul 007 (Debug-Werkzeuge). Start über Tools/Test.ps1 -Filter SL.Core.007

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_SL_DEBUG

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Debug/SLBudgetOverlay.h"
#include "Debug/SLBugReport.h"
#include "Debug/SLDebugMenuModel.h"
#include "Debug/SLDebugRegistry.h"
#include "Debug/SLDebugSubsystem.h"
#include "Debug/SLDebugTeleporter.h"
#include "Debug/SLDebugTeleports.h"
#include "Debug/SLInputRecorder.h"
#include "Engine/CollisionProfile.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Math/RandomStream.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Perf/SLPerfBudgets.h"
#include "SLCharacter.h"
#include "SLCharacterMovement.h"
#include "SLMeasureLog.h"
#include "SLPlaceholderBody.h"
#include "SLPlaceSaveSubsystem.h"
#include "SLPlayerController.h"
#include "SLServices.h"
#include "SLSurfaceSubsystem.h"
#include "SLTestGame.h"
#include "SLTestPlayer.h"
#include "SLTestStreaming.h"
#include "Save/SLSaveFile.h"

#if WITH_EDITOR
#include "SLBlockTool.h"
#include "SLBuildingAssets.h"
#include "SLTeleportTable.h"
#endif

namespace SLDebugTests
{
	const TCHAR* const MeasureFolder = TEXT("007_Debug-Werkzeuge");

	/** Mitte der Figur über dem Boden beim Aufstellen. */
	constexpr double SpawnHeightCm = 95.0;

	/** Ebener Boden um den Ursprung mit der Oberkante bei 0. */
	void AddFloor(UWorld& World, double HalfSizeCm)
	{
		constexpr double HalfHeightCm = 50.0;
		AActor* const Actor = World.SpawnActor<AActor>();
		UBoxComponent* const Box = NewObject<UBoxComponent>(Actor);
		Box->SetBoxExtent(FVector(HalfSizeCm, HalfSizeCm, HalfHeightCm));
		Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Box->SetWorldLocation(FVector(0.0, 0.0, -HalfHeightCm));
		Actor->SetRootComponent(Box);
		Box->RegisterComponent();
	}

	/** Ohne diesen Aufruf bleiben neue Akteure uninitialisiert, und die Welt kennt den Spieler nicht. */
	FSLTestGame& PrepareForActors(FSLTestGame& Game)
	{
		Game.GetWorld()->InitializeActorsForPlay(FURL());
		return Game;
	}

	/** Figur mit echten Tasten in einer vorhandenen Welt. */
	class FWalker
	{
	public:
		explicit FWalker(FSLTestGame& Game)
			: Player(PrepareForActors(Game))
		{
			UWorld& World = *Game.GetWorld();
			if (USLSurfaceSubsystem* const Surfaces = World.GetSubsystem<USLSurfaceSubsystem>())
			{
				Surfaces->OnWorldBeginPlay(World);
			}
			// Der Block für Figur und Autos im Spielstand. Im Spiel meldet er sich beim Start der Karte an.
			World.GetSubsystem<USLPlaceSaveSubsystem>()->OnWorldBeginPlay(World);
		}

		bool Spawn(FAutomationTestBase& Test, const FVector& Ground)
		{
			UWorld& World = *GetController().GetWorld();
			Character = World.SpawnActor<ASLCharacter>(Ground + FVector(0.0, 0.0, SpawnHeightCm), FRotator::ZeroRotator);
			if (!Test.TestNotNull(TEXT("Figur"), Character))
			{
				return false;
			}
			Character->DispatchBeginPlay();
			GetController().Possess(Character);
			for (int32 Frame = 0; Frame < 30; ++Frame)
			{
				RunFrame(0.01f);
			}
			return Test.TestTrue(TEXT("Figur steht auf dem Boden"), Character->GetSLMovement()->IsMovingOnGround());
		}

		/** Ein Bild. Die Welt tickt nicht von selbst. */
		void RunFrame(float DeltaSec)
		{
			if (Recorder != nullptr)
			{
				Recorder->BeginFrame(GetController(), DeltaSec);
			}
			Player.StepFrame(DeltaSec);
			GetController().GetWorld()->TimeSeconds += DeltaSec;
			Character->GetSLMovement()->TickComponent(DeltaSec, LEVELTICK_All, nullptr);
			Character->GetPlaceholderBody()->TickComponent(DeltaSec, LEVELTICK_All, nullptr);
		}

		ASLPlayerController& GetController() const { return *Player.GetController(); }

		FSLTestPlayer Player;
		USLInputRecorder* Recorder = nullptr;

		/** Gehört der Testwelt. */
		ASLCharacter* Character = nullptr;
	};

	uint32 Read32(const TArray<uint8>& Bytes, int32 Offset)
	{
		return Bytes[Offset] | Bytes[Offset + 1] << 8 | Bytes[Offset + 2] << 16 | static_cast<uint32>(Bytes[Offset + 3]) << 24;
	}

	/** Liest ein ZIP ohne Kompression. Leer, wenn etwas nicht stimmt. */
	TMap<FString, TArray<uint8>> ReadZip(const TArray<uint8>& Bytes)
	{
		constexpr int32 HeaderSize = 30;
		constexpr uint32 FileSignature = 0x04034B50;
		TMap<FString, TArray<uint8>> Files;
		int32 Offset = 0;
		while (Offset + HeaderSize <= Bytes.Num() && Read32(Bytes, Offset) == FileSignature)
		{
			const uint32 Crc = Read32(Bytes, Offset + 14);
			const int32 Size = static_cast<int32>(Read32(Bytes, Offset + 18));
			const int32 NameLength = Bytes[Offset + 26] | Bytes[Offset + 27] << 8;
			const int32 DataOffset = Offset + HeaderSize + NameLength;
			if (Size < 0 || DataOffset + Size > Bytes.Num())
			{
				return {};
			}
			FString Name;
			for (int32 Index = 0; Index < NameLength; ++Index)
			{
				Name.AppendChar(static_cast<TCHAR>(Bytes[Offset + HeaderSize + Index]));
			}
			TArray<uint8> Data(Bytes.GetData() + DataOffset, Size);
			if (FCrc::MemCrc32(Data.GetData(), Data.Num()) != Crc)
			{
				return {};
			}
			Files.Add(Name, MoveTemp(Data));
			Offset = DataOffset + Size;
		}
		return Files;
	}

	/** Schalter für Spieler, sie gehören ins Optionsmenü (Module 030 und 098) und bleiben im Shipping-Build. */
	const TCHAR* const PlayerOptions[] = {
		TEXT("sl.Camera.MotionBlur"), TEXT("sl.Camera.Vignette"), TEXT("sl.Camera.Roll"), TEXT("sl.Camera.SpeedFov"), TEXT("sl.Camera.SmoothExposure"),
		TEXT("sl.Camera.Shake"), TEXT("sl.Camera.MouseSensitivity"), TEXT("sl.Camera.StickSensitivity"), TEXT("sl.Camera.InvertY"),
		TEXT("sl.Fx.Amount")
	};

	bool IsPlayerOption(const FString& Name)
	{
		return MakeArrayView(PlayerOptions).ContainsByPredicate([&Name](const TCHAR* Option) { return Name == Option; });
	}

	/** Befehlsnamen in einer Quelldatei, die nicht in einem Block nur für Entwickler stehen. */
	TArray<FString> FindOpenCommands(const TArray<FString>& Lines)
	{
		const FString Start = TEXT("TEXT(\"sl.");
		TArray<FString> Names;
		TArray<bool> Guards;
		for (const FString& RawLine : Lines)
		{
			const FString Line = RawLine.TrimStart();
			if (Line.StartsWith(TEXT("#if")))
			{
				const bool bGuard = !Line.Contains(TEXT("#if !")) && (Line.Contains(TEXT("WITH_SL_DEBUG")) || Line.Contains(TEXT("ENABLE_DRAW_DEBUG")));
				Guards.Add(bGuard);
			}
			else if (Line.StartsWith(TEXT("#el")) && !Guards.IsEmpty())
			{
				Guards.Last() = false;
			}
			else if (Line.StartsWith(TEXT("#endif")) && !Guards.IsEmpty())
			{
				Guards.Pop();
			}
			if (Guards.Contains(true) || Line.StartsWith(TEXT("//")) || Line.StartsWith(TEXT("*")))
			{
				continue;
			}
			for (int32 At = Line.Find(Start); At != INDEX_NONE; At = Line.Find(Start, ESearchCase::CaseSensitive, ESearchDir::FromStart, At + 1))
			{
				const FString Rest = Line.RightChop(At + Start.Len() - FCString::Strlen(FSLDebugRegistry::Prefix));
				int32 Length = 0;
				Rest.FindChar(TEXT('"'), Length);
				if (!FSLDebugRegistry::ReadCategory(Rest.Left(Length)).IsEmpty())
				{
					Names.Add(Rest.Left(Length));
				}
			}
		}
		return Names;
	}

	/** Steht der Text als UTF-16 in der Datei? So legt der Compiler TEXT() ab. */
	bool ContainsText(const TArray<uint8>& Bytes, const FString& Text)
	{
		const int32 Length = Text.Len();
		for (int32 Offset = 0; Offset + 2 * Length <= Bytes.Num(); ++Offset)
		{
			int32 Matched = 0;
			while (Matched < Length && Bytes[Offset + 2 * Matched] == static_cast<uint8>(Text[Matched]) && Bytes[Offset + 2 * Matched + 1] == 0)
			{
				++Matched;
			}
			if (Matched == Length)
			{
				return true;
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLDebugHelpTest,
	"SL.Core.007.AllCommandsHelp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLDebugHelpTest::RunTest(const FString& Parameters)
{
	constexpr int32 MinCommandCount = 40;
	constexpr int32 MinHelpLength = 10;
	constexpr double MaxOpenMs = 100.0;

	const FSLTestGame Game;
	const double StartSec = FPlatformTime::Seconds();
	const TArray<FSLDebugCommand> Commands = FSLDebugRegistry::Collect(Game.GetWorld());
	FSLDebugMenuModel Model;
	Model.SetCommands(Commands);
	const double OpenMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;

	TestTrue(FString::Printf(TEXT("%d Befehle, mindestens %d"), Commands.Num(), MinCommandCount), Commands.Num() >= MinCommandCount);
	for (const FSLDebugCommand& Command : Commands)
	{
		TestTrue(FString::Printf(TEXT("%s heisst sl.<Kategorie>.<Aktion>"), *Command.Name), !Command.Category.IsEmpty());
		TestTrue(FString::Printf(TEXT("%s hat einen Hilfetext"), *Command.Name), Command.Help.Len() >= MinHelpLength);
	}
	// Ohne die Oberfläche selbst. Die ganze Zeit bis zum Bild misst man von Hand mit stat Slate.
	TestTrue(FString::Printf(TEXT("Menue fertig nach %.1f ms, erlaubt %.0f ms"), OpenMs, MaxOpenMs), OpenMs <= MaxOpenMs);

	// Drei Eingaben je Ziel: F1, Suchtext, Enter. Die richtige Zeile muss also gleich oben stehen.
	const TPair<const TCHAR*, const TCHAR*> Searches[] = {
		{ TEXT("Weather Rain"), TEXT("sl.Weather.Set Rain") },
		{ TEXT("time 21.5"), TEXT("sl.Time.Set 21.5") },
		{ TEXT("wanted 3"), TEXT("sl.Wanted.Set 3") },
		{ TEXT("money set 5000"), TEXT("sl.Money.Set 5000") },
		{ TEXT("sl.Teleport.To Hof"), TEXT("sl.Teleport.To Hof") },
		{ TEXT("overlay 1"), TEXT("sl.Debug.Overlay 1") }
	};
	for (const TPair<const TCHAR*, const TCHAR*>& Search : Searches)
	{
		Model.SetSearch(Search.Key);
		const FString First = Model.GetEntries().IsEmpty() ? FString(TEXT("nichts")) : Model.GetEntries()[0]->Line;
		TestEqual(FString::Printf(TEXT("Suche nach '%s'"), Search.Key), First, FString(Search.Value));
	}
	Model.SetSearch(FString());
	Model.StepCategory(1);
	const FString Category = Model.GetCategories()[Model.GetCategoryIndex()];
	for (const TSharedPtr<FSLDebugEntry>& Entry : Model.GetEntries())
	{
		TestEqual(TEXT("Nur Zeilen der gewaehlten Kategorie"), Entry->Category, Category);
	}

	// Ausführen, wie es das Menü tut: Die Antwort des Befehls kommt zurück.
	USLDebugSubsystem* const Tools = USLDebugSubsystem::Get(Game.GetWorld());
	if (TestNotNull(TEXT("Debug-Subsystem"), Tools))
	{
		const TArray<FString> Output = Tools->RunCommand(TEXT("sl.Time.Set 21.5"));
		TestTrue(TEXT("sl.Time.Set meldet die neue Uhrzeit"), Output.ContainsByPredicate([](const FString& Line) { return Line.Contains(TEXT("21.50 Uhr")); }));
		TestTrue(TEXT("Der Befehl steht unter den letzten"), FSLDebugMenuModel::GetRecent().Num() > 0 && FSLDebugMenuModel::GetRecent()[0] == TEXT("sl.Time.Set 21.5"));
	}
	return !HasAnyErrors();
}

#if WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLDebugTeleportTest,
	"SL.Core.007.TeleportAll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLDebugTeleportTest::RunTest(const FString& Parameters)
{
	using namespace SLDebugTests;

	constexpr int32 PlaceCount = 20;
	constexpr double MaxErrorCm = 1.0;
	const FName Map = TEXT("L_Veyara");

	const FString PackageName = FSLTeleportTable::GetFolder() / TEXT("DA_DebugTeleports");
	const USLDebugTeleports* const Teleports = FPackageName::DoesPackageExist(PackageName) ? LoadObject<USLDebugTeleports>(nullptr, *(PackageName + TEXT(".DA_DebugTeleports"))) : nullptr;
	const bool bBuildings = FPackageName::DoesPackageExist(FSLBuildingAssets::GetFolder() / TEXT("DA_Building_PH_01"));
	if (Teleports == nullptr || !bBuildings)
	{
		AddError(TEXT("Assets fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	const TArray<FSLDebugPlace> Places = Teleports->GetPlaces(Map);
	TestTrue(FString::Printf(TEXT("%d Orte in L_Veyara, mindestens %d"), Places.Num(), PlaceCount), Places.Num() >= PlaceCount);

	FSLTestGame Game;
	FString Problem;
	if (USLBlockTool::Build(*Game.GetWorld(), FVector::ZeroVector, USLBlockTool::LoadBuildings(), Problem) == nullptr)
	{
		AddError(Problem);
		return false;
	}
	AddFloor(*Game.GetWorld(), 30000.0);
	FWalker Walker(Game);
	if (!Walker.Spawn(*this, FVector(0.0, 20000.0, 0.0)))
	{
		return false;
	}

	FSLDebugTeleporter Teleporter;
	for (const FSLDebugPlace& Place : Places)
	{
		const FString Name = Place.Name.ToString();
		Teleporter.Start(*Game.GetWorld(), Place.Location, Place.View);
		TestTrue(Name + TEXT(": angekommen"), Teleporter.WasSuccessful());
		const FVector Location = Walker.Character->GetActorLocation();
		TestTrue(Name + TEXT(": richtige Stelle"), FVector::Dist2D(Location, Place.Location) <= MaxErrorCm);
		TestTrue(Name + TEXT(": richtige Blickrichtung"), FMath::Abs(FRotator::NormalizeAxis(Walker.GetController().GetControlRotation().Yaw - Place.View.Yaw)) < 0.1);

		const UCapsuleComponent& Body = *Walker.Character->GetCapsuleComponent();
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLDebugTeleportTest), /*bTraceComplex*/ false, Walker.Character);
		TestFalse(Name + TEXT(": steckt in nichts"), Game.GetWorld()->OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_Pawn, Body.GetCollisionShape(), Params));

		for (int32 Frame = 0; Frame < 50; ++Frame)
		{
			Walker.RunFrame(0.02f);
		}
		TestTrue(Name + TEXT(": steht nach 1 s auf dem Boden"), Walker.Character->GetSLMovement()->IsMovingOnGround());
		TestTrue(Name + TEXT(": nicht gefallen"), FMath::Abs(Walker.Character->GetActorLocation().Z - Location.Z) < 10.0);
	}

	// Ziel noch nicht geladen: erst warten, nach 8 s trotzdem springen.
	USLTestStreaming* const Streaming = NewObject<USLTestStreaming>(Game.GetGameInstance());
	Streaming->TakeOver(*Game.GetWorld());
	const FVector Before = Walker.Character->GetActorLocation();
	const double StartSec = FPlatformTime::Seconds();
	Teleporter.Start(*Game.GetWorld(), Places[0].Location, Places[0].View);
	TestEqual(TEXT("Laedt das Ziel vor dem Sprung"), Streaming->RequestCount, 1);
	Teleporter.Update(StartSec + 4.0);
	TestTrue(TEXT("Wartet auf das Ziel"), Teleporter.IsWaiting() && Walker.Character->GetActorLocation() == Before);
	Streaming->bReady = true;
	Teleporter.Update(StartSec + 5.0);
	TestTrue(TEXT("Springt, sobald das Ziel geladen ist"), !Teleporter.IsWaiting() && Teleporter.WasSuccessful());

	Streaming->bReady = false;
	AddExpectedMessagePlain(TEXT("noch nicht ganz geladen"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Teleporter.Start(*Game.GetWorld(), Places[1].Location, Places[1].View);
	Teleporter.Update(FPlatformTime::Seconds() + FSLDebugTeleporter::MaxWaitSec + 0.1);
	TestFalse(TEXT("Wartet hoechstens 8 s"), Teleporter.IsWaiting());

	// Ohne Boden bleibt die Figur stehen, statt aus der Welt zu fallen.
	Streaming->bReady = true;
	AddExpectedMessagePlain(TEXT("Kein Boden"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, 1);
	const FVector Safe = Walker.Character->GetActorLocation();
	Teleporter.Start(*Game.GetWorld(), FVector(5.0e6, 0.0, 0.0), FRotator::ZeroRotator);
	TestTrue(TEXT("Kein Sprung ins Leere"), !Teleporter.WasSuccessful() && Walker.Character->GetActorLocation() == Safe);
	USLServices::Get(Game.GetWorld())->Unregister<ISLStreaming>(Streaming);
	return !HasAnyErrors();
}

#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLDebugReplayTest,
	"SL.Core.007.ReplayDrift",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLDebugReplayTest::RunTest(const FString& Parameters)
{
	using namespace SLDebugTests;

	constexpr double MaxDriftCm = 50.0;
	constexpr double RecordSec = 75.0;
	constexpr double ChangeSec = 0.7;

	FSLTestGame Game;
	AddFloor(*Game.GetWorld(), 50000.0);
	FWalker Walker(Game);
	if (!Walker.Spawn(*this, FVector::ZeroVector))
	{
		return false;
	}
	ASLPlayerController& Controller = Walker.GetController();
	USLInputRecorder* const Recorder = NewObject<USLInputRecorder>(Game.GetGameInstance());
	Walker.Recorder = Recorder;
	Controller.SetInputRecorder(Recorder);
	Recorder->SetPaced(false);
	Recorder->StartRecording(Controller);

	// Laufen, Sprinten, Springen und Drehen mit schwankender Bildrate wie im echten Spiel.
	const FKey Keys[] = { EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::LeftShift, EKeys::SpaceBar };
	bool bDown[UE_ARRAY_COUNT(Keys)] = {};
	FRandomStream Random(7);
	double TurnDegPerSec = 0.0;
	double NextChangeSec = 0.0;
	double WayCm = 0.0;
	for (double TimeSec = 0.0; TimeSec < RecordSec;)
	{
		const float DeltaSec = Random.FRandRange(1.0f / 120.0f, 1.0f / 35.0f);
		if (TimeSec >= NextChangeSec)
		{
			const int32 Index = Random.RandRange(0, UE_ARRAY_COUNT(Keys) - 1);
			bDown[Index] = !bDown[Index];
			if (bDown[Index])
			{
				Walker.Player.Press(Keys[Index]);
			}
			else
			{
				Walker.Player.Release(Keys[Index]);
			}
			TurnDegPerSec = Random.FRandRange(-90.0f, 90.0f);
			NextChangeSec = TimeSec + Random.FRandRange(0.2f, 1.0f) * ChangeSec;
		}
		const FRotator View = Controller.GetControlRotation();
		Controller.SetControlRotation(FRotator(0.0, View.Yaw + TurnDegPerSec * DeltaSec, 0.0));
		const FVector Before = Walker.Character->GetActorLocation();
		Walker.RunFrame(DeltaSec);
		WayCm += FVector::Dist(Before, Walker.Character->GetActorLocation());
		TimeSec += DeltaSec;
	}

	const FSLInputRecording Recording = Recorder->GetRecording();
	TestTrue(FString::Printf(TEXT("Die Aufnahme deckt %.1f s ab, mindestens %.0f"), Recording.DurationSec, USLInputRecorder::KeepSec), Recording.DurationSec >= USLInputRecorder::KeepSec);
	TestTrue(TEXT("Aeltere Eingaben fallen weg"), Recording.DurationSec < RecordSec);
	TestTrue(FString::Printf(TEXT("Die Figur ist %.0f m gelaufen"), WayCm / 100.0), WayCm > 5000.0);

	// Über eine Datei, denn so kommt die Aufnahme aus einem Fehlerbericht zurück.
	FSLInputRecording Loaded;
	const TArray<uint8> Bytes = Recording.Encode();
	if (!TestTrue(TEXT("Aufnahme lesbar"), FSLInputRecording::Decode(Bytes, Loaded)))
	{
		return false;
	}
	TArray<uint8> Damaged = Bytes;
	Damaged.SetNum(Damaged.Num() / 2);
	FSLInputRecording Ignored;
	TestFalse(TEXT("Halbe Datei wird abgelehnt"), FSLInputRecording::Decode(Damaged, Ignored));

	// Losgelassene Tasten sollen die Wiedergabe nicht beeinflussen, ebenso wenig eine Taste mittendrin.
	const bool bOldFixedStep = FApp::UseFixedTimeStep();
	if (!TestTrue(TEXT("Wiedergabe beginnt"), Recorder->StartReplay(Controller, Loaded)))
	{
		return false;
	}
	TestTrue(TEXT("Fester Schritt von 1/60 s"), FApp::UseFixedTimeStep() && FMath::IsNearlyEqual(FApp::GetFixedDeltaTime(), USLInputRecorder::ReplayStepSec));
	int32 FrameCount = 0;
	const int32 MaxFrameCount = FMath::CeilToInt32(RecordSec / USLInputRecorder::ReplayStepSec);
	while (Recorder->IsReplaying() && FrameCount < MaxFrameCount)
	{
		if (FrameCount == 600)
		{
			Walker.Player.Press(EKeys::S);
		}
		Walker.RunFrame(static_cast<float>(USLInputRecorder::ReplayStepSec));
		++FrameCount;
	}
	TestFalse(TEXT("Wiedergabe zu Ende"), Recorder->IsReplaying());
	TestTrue(TEXT("Zeitschritt wieder wie vorher"), FApp::UseFixedTimeStep() == bOldFixedStep);
	const USLInputRecorder::FDrift& Drift = Recorder->GetDrift();
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("ReplayDrift"));
	Log.AddRange(TEXT("Abweichung am Ende"), Drift.EndCm, TEXT("cm"), 0.0, MaxDriftCm);
	Log.AddRange(TEXT("Groesste Abweichung unterwegs"), Drift.MaxCm, TEXT("cm"), 0.0, MaxDriftCm);
	// Eine Taste rückt um höchstens ein halbes Bild. Muss die Wiedergabe mehr ausgleichen, hängt die Bewegung selbst von der Bildrate ab.
	double MaxSpeed = 0.0;
	for (const FSLInputFrame& Frame : Recording.Frames)
	{
		MaxSpeed = FMath::Max(MaxSpeed, Frame.Velocity.Size2D());
	}
	const double MaxShiftCm = MaxSpeed * USLInputRecorder::ReplayStepSec / 2.0;
	Log.AddRange(TEXT("Unterwegs ausgeglichen"), Drift.CorrectedCm, TEXT("cm"), 0.0, Recording.Events.Num() * MaxShiftCm);
	Controller.SetInputRecorder(nullptr);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLDebugOverlayTest,
	"SL.Core.007.OverlayCost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLDebugOverlayTest::RunTest(const FString& Parameters)
{
	constexpr double MaxCostMs = 0.1;
	constexpr int32 FramesPerSec = 60;
	constexpr int32 TestSec = 20;

	USLPerfBudgets* const Budgets = NewObject<USLPerfBudgets>();
	FSLBudgetOverlay Overlay(*Budgets);
	int32 UpdateCount = 0;
	const double StartSec = FPlatformTime::Seconds();
	for (int32 Frame = 0; Frame <= TestSec * FramesPerSec; ++Frame)
	{
		UpdateCount += Overlay.Update(static_cast<double>(Frame) / FramesPerSec, Frame + 1) ? 1 : 0;
	}
	const double CostMs = (FPlatformTime::Seconds() - StartSec) * 1000.0 / (TestSec * FramesPerSec);
	FSLMeasureLog(*this, SLDebugTests::MeasureFolder, TEXT("OverlayCost")).AddRange(TEXT("Anzeige je Bild"), CostMs, TEXT("ms"), 0.0, MaxCostMs);
	TestTrue(FString::Printf(TEXT("%d neue Anzeigen in %d s, erwartet 4 je Sekunde"), UpdateCount, TestSec), FMath::Abs(UpdateCount - 4 * TestSec) <= 1);

	const auto FindFrameRow = [&Overlay]() { return Overlay.GetRows().FindByPredicate([](const FSLBudgetOverlay::FRow& Row) { return Row.Text.StartsWith(TEXT("Bild")); }); };
	const FSLBudgetOverlay::FRow* Row = FindFrameRow();
	TestTrue(TEXT("16,7 ms je Bild liegen ueber 16,6 ms"), Row != nullptr && Row->bOver);
	Budgets->FrameMs = 20.0f;
	Overlay.Update(TestSec + 1.0, TestSec * FramesPerSec + FramesPerSec + 1);
	Row = FindFrameRow();
	TestTrue(TEXT("Im Budget bleibt die Zeile weiss"), Row != nullptr && !Row->bOver);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLDebugStripTest,
	"SL.Core.007.ShippingStrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLDebugStripTest::RunTest(const FString& Parameters)
{
	using namespace SLDebugTests;

	const FString SourceFolder = FPaths::ConvertRelativePathToFull(FPaths::GameSourceDir());
	TArray<FString> Files;
	IFileManager::Get().FindFilesRecursive(Files, *SourceFolder, TEXT("*.cpp"), /*Files*/ true, /*Directories*/ false);
	IFileManager::Get().FindFilesRecursive(Files, *SourceFolder, TEXT("*.h"), /*Files*/ true, /*Directories*/ false, /*bClearFileNames*/ false);
	TestTrue(TEXT("Quelltext gefunden"), Files.Num() > 0);
	int32 OptionCount = 0;
	for (const FString& File : Files)
	{
		// Editor und Tests gehören nicht in den Shipping-Build, siehe Salzlinie.Target.cs.
		TArray<FString> Lines;
		if (File.Contains(TEXT("/SLEditor/")) || File.Contains(TEXT("/SLTests/")) || !FFileHelper::LoadFileToStringArray(Lines, *File))
		{
			continue;
		}
		for (const FString& Name : FindOpenCommands(Lines))
		{
			TestTrue(FString::Printf(TEXT("%s in %s steht ausserhalb von #if WITH_SL_DEBUG"), *Name, *FPaths::GetCleanFilename(File)), IsPlayerOption(Name));
			OptionCount += IsPlayerOption(Name) ? 1 : 0;
		}
	}
	TestEqual(TEXT("Nur die Schalter fuer Spieler bleiben"), OptionCount, static_cast<int32>(UE_ARRAY_COUNT(PlayerOptions)));

	// Gegenprobe: Der Suchlauf muss einen offenen Befehl finden.
	TestEqual(TEXT("Findet einen offenen Befehl"), FindOpenCommands({ TEXT("#if WITH_EDITOR"), TEXT("	TEXT(\"sl.Test.Open\"),"), TEXT("#endif") }).Num(), 1);
	TestEqual(TEXT("Laesst einen geschuetzten Befehl durch"), FindOpenCommands({ TEXT("#if WITH_SL_DEBUG"), TEXT("	TEXT(\"sl.Test.Open\"),"), TEXT("#endif") }).Num(), 0);

	const FString Program = FPaths::ProjectDir() / TEXT("Binaries/Win64/Salzlinie-Win64-Shipping.exe");
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *Program, FILEREAD_Silent))
	{
		AddWarning(TEXT("Kein Shipping-Build da, geprueft ist nur der Quelltext. Erst Tools/Build.ps1 -Configuration Shipping, dann diesen Test noch einmal"));
		return !HasAnyErrors();
	}
	for (const FSLDebugCommand& Command : FSLDebugRegistry::Collect(nullptr))
	{
		if (!IsPlayerOption(Command.Name))
		{
			TestFalse(FString::Printf(TEXT("%s steht im Shipping-Build"), *Command.Name), ContainsText(Bytes, Command.Name));
		}
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLDebugReportTest,
	"SL.Core.007.ReportContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLDebugReportTest::RunTest(const FString& Parameters)
{
	using namespace SLDebugTests;

	constexpr double MaxReportSec = 3.0;
	const FIntPoint ImageSize(2560, 1440);
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("SLTestReports");
	IFileManager::Get().DeleteDirectory(*Folder, /*RequireExists*/ false, /*Tree*/ true);

	FSLTestGame Game;
	AddFloor(*Game.GetWorld(), 5000.0);
	FWalker Walker(Game);
	if (!Walker.Spawn(*this, FVector(1000.0, 500.0, 0.0)))
	{
		return false;
	}

	FSLBugReport Report;
	Report.UseFolder(Folder);
	TArray<FColor> Pixels;
	FRandomStream Random(1);
	for (int32 Index = 0; Index < ImageSize.X * ImageSize.Y; ++Index)
	{
		Pixels.Add(FColor(static_cast<uint8>(Index % ImageSize.X / 10), static_cast<uint8>(Random.RandRange(0, 255)), 80, 0));
	}
	Report.SetImage(ImageSize.X, ImageSize.Y, Pixels);

	FSLBugReport::FInput Input;
	Input.Description = TEXT("Auto steckt fest");
	Input.RecentCommands = { TEXT("sl.Time.Set 12") };
	Input.Inputs = { 1, 2, 3 };
	TestTrue(TEXT("Bericht beginnt"), Report.Start(*Game.GetGameInstance(), MoveTemp(Input)));
	const double EndSec = FPlatformTime::Seconds() + 30.0;
	while (Report.IsBusy() && FPlatformTime::Seconds() < EndSec)
	{
		Report.Update(FPlatformTime::Seconds());
		FPlatformProcess::Sleep(0.001f);
	}
	TestFalse(TEXT("Bericht fertig"), Report.IsBusy());
	FSLMeasureLog(*this, MeasureFolder, TEXT("ReportContent")).AddRange(TEXT("Dauer eines Berichts"), Report.GetDurationSec(), TEXT("s"), 0.0, MaxReportSec);

	TArray<uint8> Bytes;
	TestTrue(TEXT("ZIP geschrieben"), FFileHelper::LoadFileToArray(Bytes, *Report.GetFile()));
	const TMap<FString, TArray<uint8>> Files = ReadZip(Bytes);
	for (const TCHAR* const Name : { TEXT("Bericht.txt"), TEXT("Bild.png"), TEXT("Log.txt"), TEXT("Spielstand.sav"), TEXT("Ereignisse.csv"), TEXT("Eingaben.slinput") })
	{
		const TArray<uint8>* const Data = Files.Find(Name);
		TestTrue(FString::Printf(TEXT("%s ist im ZIP und nicht leer"), Name), Data != nullptr && !Data->IsEmpty());
	}
	if (HasAnyErrors())
	{
		return false;
	}

	FString Text;
	FFileHelper::BufferToString(Text, Files[TEXT("Bericht.txt")].GetData(), Files[TEXT("Bericht.txt")].Num());
	for (const TCHAR* const Part : { TEXT("Auto steckt fest"), TEXT("sl.Teleport.At 1000 500"), TEXT("sl.Time.Set 12"), TEXT("Wetter"), TEXT("Rechner: ") })
	{
		TestTrue(FString::Printf(TEXT("Bericht.txt nennt '%s'"), Part), Text.Contains(Part));
	}
	FSLSaveData Save;
	TestTrue(TEXT("Spielstand lesbar"), FSLSaveFile::Decode(Files[TEXT("Spielstand.sav")], Save) == ESLSaveResult::Ok && !Save.Blocks.IsEmpty());
	const TArray<uint8>& Png = Files[TEXT("Bild.png")];
	TestTrue(TEXT("Bild ist ein PNG"), Png.Num() > 8 && Png[1] == 'P' && Png[2] == 'N' && Png[3] == 'G');
	IFileManager::Get().DeleteDirectory(*Folder, /*RequireExists*/ false, /*Tree*/ true);
	return !HasAnyErrors();
}

#endif
