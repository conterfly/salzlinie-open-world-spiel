// Tests für Modul 028 (Partikel) ohne Grafikkarte. Start über Tools/Test.ps1 -Filter SL.Render.028
// GpuCost steht in SLFxGpuTests.cpp und braucht einen eigenen Lauf.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Data/SLSurfaceTable.h"
#include "Engine/World.h"
#include "GameplayTagsManager.h"
#include "Interfaces/SLEffects.h"
#include "Interfaces/SLGroundTracks.h"
#include "Misc/AutomationTest.h"
#include "SLFxBurstComponent.h"
#include "SLFxDef.h"
#include "SLFxSettings.h"
#include "SLFxSubsystem.h"
#include "SLFxTags.h"
#include "SLGameplayTags.h"
#include "SLMeasureLog.h"
#include "SLRoofMap.h"
#include "SLServices.h"
#include "SLSmokeBook.h"
#include "SLSmokeSolver.h"
#include "SLTestGame.h"
#include "SLTestSurface.h"

namespace SLFxTests
{
	const TCHAR* const MeasureFolder = TEXT("028_Partikel");
	constexpr double FrameSec = 1.0 / 60.0;
	constexpr double CmInM = 100.0;

	/** Kleines Spiel mit laufenden Partikeln. Die Kamera steht im Nullpunkt. */
	struct FStage
	{
		explicit FStage(FAutomationTestBase& Test)
			: Fx(Game.GetWorld()->GetSubsystem<USLFxSubsystem>())
		{
			if (!Test.TestNotNull(TEXT("USLFxSubsystem"), Fx))
			{
				return;
			}
			if (Fx->GetSettings().Effects.IsEmpty() || Fx->GetSettings().Materials.IsEmpty())
			{
				Test.AddError(TEXT("DA_FxSettings fehlt oder ist leer. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
				return;
			}
			// Die leere Testwelt startet kein Spiel, deshalb von Hand.
			Fx->OnWorldBeginPlay(*Game.GetWorld());
			Fx->Update(View, 0.0);
			bReady = true;
		}

		void Run(double Seconds)
		{
			const int32 FrameCount = FMath::RoundToInt32(Seconds / FrameSec);
			for (int32 Frame = 0; Frame < FrameCount; ++Frame)
			{
				Fx->Update(View, FrameSec);
			}
		}

		/** Meldet einen Boden an, der überall gleich ist. */
		FSLSurfaceState& UseGround()
		{
			USLTestSurface* const Surface = NewObject<USLTestSurface>(Game.GetWorld());
			USLServices::Get(Game.GetWorld())->Register<ISLSurfaceQuery>(Surface);
			return Surface->State;
		}

		FSLTestGame Game;
		USLFxSubsystem* Fx = nullptr;
		FSLFxView View;
		bool bReady = false;
	};

	/** Alle spielbaren Effekte, also die untersten Tags unter SL.Fx. */
	TArray<FGameplayTag> GetEffectTags()
	{
		TArray<FGameplayTag> Tags;
		for (const FGameplayTag& Tag : UGameplayTagsManager::Get().RequestGameplayTagChildren(SLFxTags::Fx))
		{
			TArray<FString> Levels;
			Tag.ToString().ParseIntoArray(Levels, TEXT("."));
			if (Levels.Num() == 4)
			{
				Tags.Add(Tag);
			}
		}
		return Tags;
	}

	/** Zahlen eines Teilchens, wie sie der Katalog wirklich liefert. */
	TArray<FSLFxBurst> GetAllBursts(FStage& Stage)
	{
		TArray<FSLFxBurst> Bursts;
		for (const USLFxDef* const Def : Stage.Fx->GetSettings().Effects)
		{
			const int32 Id = Stage.Fx->Start(Def->Effect, FVector(500.0, 0.0, 0.0), FVector::UpVector);
			for (const USLFxBurstComponent* const Burst : Stage.Fx->GetShown())
			{
				FSLFxBurst Values = Burst->GetBurst();
				Values.StopSec = -1.0f;
				Bursts.Add(Values);
			}
			Stage.Fx->Stop(Id);
			Stage.Run(12.0);
		}
		return Bursts;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxCatalogTest, "SL.Render.028.Catalog", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxCatalogTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	FStage Stage(*this);
	if (!Stage.bReady)
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Catalog"));
	const USLFxSettings& Settings = Stage.Fx->GetSettings();
	const TArray<FGameplayTag> Tags = GetEffectTags();
	Log.AddRange(TEXT("Effekte im Katalog"), Settings.Effects.Num(), TEXT(""), 60.0, 60.0);
	Log.AddRange(TEXT("Tags"), Tags.Num(), TEXT(""), 60.0, 60.0);
	Log.AddRange(TEXT("Bausteine"), Settings.Parts.Num(), TEXT(""), 1.0, USLFxSettings::MaxPartCount);
	TSet<FName> Used;
	for (const FGameplayTag& Tag : Tags)
	{
		const USLFxDef* const Def = Stage.Fx->FindDef(Tag);
		if (!TestNotNull(*(Tag.ToString() + TEXT(" hat einen Eintrag")), Def))
		{
			continue;
		}
		for (const FName Part : Def->Parts)
		{
			TestNotNull(*(Tag.ToString() + TEXT(": Baustein ") + Part.ToString()), Settings.FindPart(Part));
			Used.Add(Part);
		}
		// Nach einer Explosion sind neue Effekte kurz kleiner, aus einer einzelnen Wolke wird dann manchmal keine.
		bool bShown = false;
		constexpr int32 MaxTryCount = 20;
		for (int32 Try = 0; Try < MaxTryCount && !bShown; ++Try)
		{
			bShown = Stage.Fx->Play(Tag, FVector(500.0, 0.0, 0.0), FVector::UpVector);
			Stage.Run(0.1);
		}
		TestTrue(Tag.ToString() + TEXT(" ist zu sehen"), bShown);
	}
	TestEqual(TEXT("Jeder Baustein wird gebraucht"), Used.Num(), Settings.Parts.Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxPoolReuseTest, "SL.Render.028.PoolReuse", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxPoolReuseTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	FStage Stage(*this);
	if (!Stage.bReady)
	{
		return false;
	}
	constexpr int32 PlayCount = 500;
	constexpr double TotalSec = 10.0;
	int32 PlayedCount = 0;
	for (int32 Index = 0; Index < PlayCount; ++Index)
	{
		PlayedCount += Stage.Fx->Play(SLFxTags::Sparks_Metal, FVector(800.0, 10.0 * (Index % 40), 0.0), FVector::UpVector) ? 1 : 0;
		Stage.Fx->Update(Stage.View, TotalSec / PlayCount);
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("PoolReuse"));
	Log.AddRange(TEXT("Gespielt"), PlayedCount, TEXT(""), PlayCount, PlayCount);
	Log.AddRange(TEXT("Angelegte Bauteile"), Stage.Fx->GetCreatedCount(), TEXT(""), 1.0, 40.0);
	Stage.Run(3.0);
	TestEqual(TEXT("Am Ende ist alles verschwunden"), Stage.Fx->GetActiveCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxBudgetCapTest, "SL.Render.028.BudgetCap", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxBudgetCapTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	FStage Stage(*this);
	if (!Stage.bReady)
	{
		return false;
	}
	const TArray<TObjectPtr<USLFxDef>>& Effects = Stage.Fx->GetSettings().Effects;
	constexpr int32 EffectCount = 200;
	for (int32 Index = 0; Index < EffectCount; ++Index)
	{
		const double AngleRad = 0.7 * Index;
		const FVector Place = FVector(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0) * ((3.0 + Index % 80) * CmInM);
		Stage.Fx->Start(Effects[Index % Effects.Num()]->Effect, Place, FVector::UpVector);
	}
	const int32 FireId = Stage.Fx->Start(SLFxTags::Fire_Car, FVector(1500.0, 0.0, 0.0), FVector::UpVector);
	TestTrue(TEXT("Das brennende Auto laeuft"), FireId != 0);
	Stage.Run(0.5);
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("BudgetCap"));
	double MostMs = 0.0;
	int32 MostParticles = 0;
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		Stage.Fx->Update(Stage.View, FrameSec);
		MostMs = FMath::Max(MostMs, Stage.Fx->GetBudget().GetCostMs());
		MostParticles = FMath::Max(MostParticles, Stage.Fx->GetBudget().GetParticleCount());
	}
	Log.AddRange(TEXT("Geschaetzte Kosten nach 0,5 s"), MostMs, TEXT("ms"), 0.01, Stage.Fx->GetSettings().BudgetMs + UE_DOUBLE_SMALL_NUMBER);
	Log.AddRange(TEXT("Teilchen"), MostParticles, TEXT(""), 1.0, 40000.0);
	Log.AddRange(TEXT("Menge neuer Effekte"), Stage.Fx->GetBudget().GetAmount01(), TEXT("Anteil"), 0.1, 0.9);

	TestTrue(TEXT("Das brennende Auto bleibt"), Stage.Fx->GetActiveCount(SLFxTags::Fire_Car) > 0);
	int32 NearCount = 0;
	int32 FarCount = 0;
	for (const USLFxBurstComponent* const Burst : Stage.Fx->GetShown())
	{
		(FVector::Dist(Burst->GetComponentLocation(), Stage.View.Place) > Stage.Fx->GetSettings().DropFromM * CmInM ? FarCount : NearCount) += 1;
	}
	TestTrue(TEXT("In der Naehe bleibt etwas uebrig"), NearCount > 0);
	Log.AddRange(TEXT("Bauteile ueber 40 m"), FarCount, TEXT(""), 0.0, NearCount);

	// Mitten in einer Explosion: Sie wird dünner, verschwindet aber nicht und nimmt den Funken daneben nichts weg.
	FStage Close(*this);
	Close.Fx->Play(SLFxTags::Explosion_Car, FVector(300.0, 0.0, 0.0), FVector::UpVector);
	Close.Fx->Play(SLFxTags::Sparks_Metal, FVector(400.0, 100.0, 0.0), FVector::UpVector);
	double CloseMs = 0.0;
	for (int32 Frame = 0; Frame < 30; ++Frame)
	{
		Close.Fx->Update(Close.View, FrameSec);
		CloseMs = FMath::Max(CloseMs, Close.Fx->GetBudget().GetCostMs());
	}
	TestEqual(TEXT("Die Explosion ist noch da"), Close.Fx->GetActiveCount(SLFxTags::Explosion_Car), 1);
	TestEqual(TEXT("Die Funken auch"), Close.Fx->GetActiveCount(SLFxTags::Sparks_Metal), 1);
	Log.AddRange(TEXT("Mitten in der Explosion"), CloseMs, TEXT("ms"), 0.01, 0.40);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxRoofNoRainTest, "SL.Render.028.RoofNoRain", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxRoofNoRainTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	// Freie Fläche mit einem Dach von 10 x 10 m in 4 m Höhe. M_Precipitation und M_RainSplash lesen dieselbe Karte.
	constexpr double RoofHalfCm = 500.0;
	constexpr double RoofCm = 400.0;
	FSLRoofMap Roofs;
	Roofs.MoveTo(FVector::ZeroVector);
	const int32 HalfCount = FSLRoofMap::PixelCount / 2;
	for (int32 Y = -HalfCount; Y < HalfCount; ++Y)
	{
		for (int32 X = -HalfCount; X < HalfCount; ++X)
		{
			const FIntPoint Cell(X, Y);
			const FVector2D Center = Roofs.GetMap().GetCellCenter(Cell);
			const bool bRoof = Center.GetAbs().GetMax() < RoofHalfCm;
			Roofs.GetMap().At(Cell) = FLinearColor(bRoof ? static_cast<float>(RoofCm) : 0.0f, 1.0f, 1.0f, 1.0f);
		}
	}
	const FVector Calm(0.0, 0.0, -750.0);
	const FVector Storm(900.0, 0.0, -750.0);
	FRandomStream Random(28);
	constexpr int32 PointCount = 100;
	int32 WetCount = 0;
	int32 OpenCount = 0;
	int32 StormWetCount = 0;
	for (int32 Index = 0; Index < PointCount; ++Index)
	{
		const FVector Under(Random.FRandRange(-450.0f, 450.0f), Random.FRandRange(-450.0f, 450.0f), Random.FRandRange(10.0f, 370.0f));
		WetCount += Roofs.IsRainBlocked(Under, Calm) ? 0 : 1;
		// Im Lee trifft der schräge Regen auch dort, wo gerade darüber kein Dach mehr ist, und in Luv kommt er unter die Kante.
		StormWetCount += Roofs.IsRainBlocked(FVector(-RoofHalfCm + 30.0, Under.Y, 20.0), Storm) ? 0 : 1;
		OpenCount += Roofs.IsRainBlocked(FVector(Random.FRandRange(1200.0f, 2500.0f), Under.Y, Under.Z), Calm) ? 0 : 1;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("RoofNoRain"));
	Log.AddRange(TEXT("Ueberdachte Punkte mit Tropfen"), WetCount, TEXT(""), 0.0, 1.0);
	Log.AddRange(TEXT("Freie Punkte mit Tropfen"), OpenCount, TEXT(""), PointCount, PointCount);
	Log.AddRange(TEXT("Sturm: Punkte an der Dachkante mit Tropfen"), StormWetCount, TEXT(""), PointCount, PointCount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxSurfaceMatchTest, "SL.Render.028.SurfaceMatch", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxSurfaceMatchTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	FStage Stage(*this);
	if (!Stage.bReady)
	{
		return false;
	}
	FSLSurfaceState& Ground = Stage.UseGround();
	TSet<FGameplayTag> Played;
	for (const FSLSurfaceRow& Row : Stage.Fx->GetSettings().Surfaces->Rows)
	{
		Ground.Type = Row.Type;
		const FGameplayTag Effect = USLFxSubsystem::GetImpactEffect(Row.Type);
		const FString Name = Row.Type.ToString();
		TestEqual(Name + TEXT(": Name passt zum Boden"), Effect.ToString(), Name.Replace(TEXT("SL.Surface."), TEXT("SL.Fx.Impact.")));
		const int32 Before = Stage.Fx->GetActiveCount(Effect);
		TestTrue(Name + TEXT(": Einschlag"), Stage.Fx->PlayImpact(FVector(600.0, 0.0, 0.0), FVector::UpVector));
		TestEqual(Name + TEXT(": genau der passende Effekt laeuft"), Stage.Fx->GetActiveCount(Effect), Before + 1);
		Played.Add(Effect);
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("SurfaceMatch"));
	Log.AddRange(TEXT("Verschiedene Effekte"), Played.Num(), TEXT(""), 8.0, 8.0);

	// Der Staub hat die Farbe des Bodens.
	Stage.Run(8.0);
	Ground.Type = SLTags::Surface_Sand;
	Stage.Fx->PlayImpact(FVector(600.0, 0.0, 0.0), FVector::UpVector);
	const FLinearColor Dust = Stage.Fx->GetSettings().Surfaces->FindRow(SLTags::Surface_Sand)->DustColor;
	for (const USLFxBurstComponent* const Burst : Stage.Fx->GetShown())
	{
		const FLinearColor Color = Burst->GetBurst().Color;
		TestTrue(TEXT("Farbe des Sands"), FLinearColor(Color.R, Color.G, Color.B).Equals(FLinearColor(Dust.R, Dust.G, Dust.B), 0.01f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxStartDelayTest, "SL.Render.028.StartDelay", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxStartDelayTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	FStage Stage(*this);
	if (!Stage.bReady)
	{
		return false;
	}
	ISLEffects* const Effects = USLServices::Find<ISLEffects>(Stage.Game.GetWorld());
	TestTrue(TEXT("USLFxSubsystem ist als Dienst angemeldet"), Effects == Cast<ISLEffects>(Stage.Fx));
	Effects->Play(SLFxTags::Sparks_Metal, FVector(500.0, 0.0, 0.0), FVector::UpVector);
	Stage.Fx->Update(Stage.View, FrameSec);
	const TArray<const USLFxBurstComponent*> Shown = Stage.Fx->GetShown();
	if (!TestEqual(TEXT("Im naechsten Bild gibt es das Bauteil"), Shown.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("Es ist sichtbar"), Shown[0]->GetVisibleFlag());
	const FSLFxBurst& Burst = Shown[0]->GetBurst();
	int32 AliveCount = 0;
	for (int32 Index = 0; Index < FMath::RoundToInt32(Burst.Count); ++Index)
	{
		AliveCount += FSLFxFlight::Get(Burst, Index, FrameSec).bAlive ? 1 : 0;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("StartDelay"));
	Log.AddRange(TEXT("Funken im ersten Bild"), AliveCount, TEXT(""), 1.0, Burst.Count);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxDistanceCullTest, "SL.Render.028.DistanceCull", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxDistanceCullTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	FStage Stage(*this);
	if (!Stage.bReady)
	{
		return false;
	}
	TestFalse(TEXT("Funken in 80 m entstehen nicht"), Stage.Fx->Play(SLFxTags::Sparks_Metal, FVector(8000.0, 0.0, 0.0), FVector::UpVector));
	TestEqual(TEXT("Kein Bauteil angelegt"), Stage.Fx->GetCreatedCount(), 0);
	TestTrue(TEXT("Funken in 50 m schon"), Stage.Fx->Play(SLFxTags::Sparks_Metal, FVector(5000.0, 0.0, 0.0), FVector::UpVector));

	// Ein Feuer wartet, bis jemand nahe genug ist, und geht weit weg wieder schlafen.
	const int32 Fire = Stage.Fx->Start(SLFxTags::Fire_Small, FVector(20000.0, 0.0, 0.0), FVector::UpVector);
	TestTrue(TEXT("Das Feuer ist angemeldet"), Fire != 0);
	Stage.Run(2.0);
	TestEqual(TEXT("Weit weg brennt nichts"), Stage.Fx->GetActiveCount(SLFxTags::Fire_Small), 0);
	Stage.View.Place = FVector(19000.0, 0.0, 0.0);
	Stage.Run(0.1);
	TestEqual(TEXT("In der Naehe brennt es"), Stage.Fx->GetActiveCount(SLFxTags::Fire_Small), 1);
	Stage.View.Place = FVector::ZeroVector;
	Stage.Run(0.1);
	TestEqual(TEXT("Danach nicht mehr"), Stage.Fx->GetActiveCount(SLFxTags::Fire_Small), 0);
	Stage.View.Place = FVector(19000.0, 0.0, 0.0);
	Stage.Run(1.0);
	Stage.Fx->Stop(Fire);
	Stage.Run(0.2);
	TestEqual(TEXT("Nach Stop lodert es noch aus"), Stage.Fx->GetActiveCount(SLFxTags::Fire_Small), 1);
	Stage.Run(4.0);
	TestEqual(TEXT("Dann ist es aus"), Stage.Fx->GetActiveCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxTiresTest, "SL.Render.028.Tires", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxTiresTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	FStage Stage(*this);
	if (!Stage.bReady)
	{
		return false;
	}
	struct FCase
	{
		const TCHAR* Name;
		FGameplayTag Surface;
		float SoftCm;
		float WetPct;
		float MoisturePct;
		double SpeedKmh;
		float SlipPct;
		FGameplayTag Expected;
	};
	const FCase Cases[] =
	{
		{ TEXT("Rollen auf Asphalt"), SLTags::Surface_Asphalt, 0.0f, 0.0f, 0.0f, 80.0, 3.0f, FGameplayTag() },
		{ TEXT("24 % Schlupf"), SLTags::Surface_Asphalt, 0.0f, 0.0f, 0.0f, 80.0, 24.0f, FGameplayTag() },
		{ TEXT("26 % Schlupf"), SLTags::Surface_Asphalt, 0.0f, 0.0f, 0.0f, 80.0, 26.0f, SLFxTags::Tire_Smoke },
		{ TEXT("Durchdrehen im Stand"), SLTags::Surface_Asphalt, 0.0f, 0.0f, 0.0f, 0.0, 100.0f, SLFxTags::Tire_Smoke },
		{ TEXT("Nasse Strasse"), SLTags::Surface_Asphalt, 0.0f, 90.0f, 0.0f, 80.0, 60.0f, SLFxTags::Tire_Spray },
		{ TEXT("Sand mit 19 km/h"), SLTags::Surface_Sand, 10.0f, 0.0f, 0.0f, 19.0, 0.0f, FGameplayTag() },
		{ TEXT("Sand mit 21 km/h"), SLTags::Surface_Sand, 10.0f, 0.0f, 0.0f, 21.0, 0.0f, SLFxTags::Tire_Sand },
		{ TEXT("Kiesweg"), SLTags::Surface_Gravel, 3.0f, 0.0f, 0.0f, 50.0, 0.0f, SLFxTags::Tire_Gravel },
		{ TEXT("Trockener Feldweg"), SLTags::Surface_Dirt, 5.0f, 0.0f, 10.0f, 50.0, 0.0f, SLFxTags::Tire_Dust },
		{ TEXT("Nasser Feldweg"), SLTags::Surface_Dirt, 5.0f, 0.0f, 80.0f, 50.0, 0.0f, SLFxTags::Tire_Mud },
		{ TEXT("Rollen auf der Wiese"), SLTags::Surface_Grass, 4.0f, 0.0f, 20.0f, 50.0, 0.0f, FGameplayTag() },
		{ TEXT("Durchdrehen auf der Wiese"), SLTags::Surface_Grass, 4.0f, 0.0f, 20.0f, 10.0, 80.0f, SLFxTags::Tire_Grass }
	};
	constexpr double KmhPerMs = 3.6;
	for (const FCase& Case : Cases)
	{
		FSLSurfaceState Ground;
		Ground.Type = Case.Surface;
		Ground.SoftDepthCm = Case.SoftCm;
		Ground.WetnessPct = Case.WetPct;
		Ground.MoisturePct = Case.MoisturePct;
		Ground.Dust01 = 0.5f;
		FSLTireMotion Motion;
		Motion.Place = FVector(600.0, 0.0, 0.0);
		Motion.MoveMs = FVector(Case.SpeedKmh / KmhPerMs, 0.0, 0.0);
		Motion.SlipPct = Case.SlipPct;
		Motion.RubMs = Case.SpeedKmh > 0.0 ? static_cast<float>(Motion.MoveMs.X * Case.SlipPct / 100.0) : 12.0f;
		Stage.Fx->AddTireMotion(Motion, Ground);
		TestEqual(FString(Case.Name) + TEXT(": Zahl der Effekte"), Stage.Fx->GetActiveCount(), Case.Expected.IsValid() ? 1 : 0);
		if (Case.Expected.IsValid())
		{
			TestEqual(FString(Case.Name) + TEXT(": richtiger Effekt"), Stage.Fx->GetActiveCount(Case.Expected), 1);
		}
		Stage.Run(5.0);
		TestEqual(FString(Case.Name) + TEXT(": verschwindet wieder"), Stage.Fx->GetActiveCount(), 0);
	}

	// Ein Auto im Drift: zwei Räder, 3 s lang quer an der Kamera vorbei.
	constexpr double DriftMs = 14.0;
	constexpr int32 DriftFrameCount = 180;
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Tires"));
	double MostMs = 0.0;
	const FSLSurfaceState Road;
	for (int32 Frame = 0; Frame < DriftFrameCount; ++Frame)
	{
		for (int32 Wheel = 0; Wheel < 2; ++Wheel)
		{
			FSLTireMotion Motion;
			Motion.Place = FVector(800.0 + 150.0 * Wheel, DriftMs * CmInM * FrameSec * (Frame - DriftFrameCount / 2), 0.0);
			Motion.MoveMs = FVector(0.0, DriftMs, 0.0);
			Motion.SlipPct = 50.0f;
			Motion.RubMs = 9.0f;
			Motion.Wheel = Wheel;
			Stage.Fx->AddTireMotion(Motion, Road);
		}
		Stage.Fx->Update(Stage.View, FrameSec);
		MostMs = FMath::Max(MostMs, Stage.Fx->GetBudget().GetCostMs());
	}
	Log.AddRange(TEXT("Drift in 8 m Abstand"), MostMs, TEXT("ms"), 0.01, 0.40);
	Log.AddRange(TEXT("Wolken im Bild"), Stage.Fx->GetActiveCount(SLFxTags::Tire_Smoke), TEXT(""), 20.0, 60.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxFlightTest, "SL.Render.028.Flight", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxFlightTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	FStage Stage(*this);
	if (!Stage.bReady)
	{
		return false;
	}
	int32 OutsideCount = 0;
	int32 BuriedCount = 0;
	int32 PointCount = 0;
	const TArray<FSLFxBurst> Bursts = GetAllBursts(Stage);
	for (const FSLFxBurst& Burst : Bursts)
	{
		const FBox Bounds = FSLFxFlight::GetBounds(Burst);
		for (int32 Index = 0; Index < FMath::RoundToInt32(Burst.Count); ++Index)
		{
			constexpr int32 StepCount = 40;
			for (int32 Step = 0; Step < StepCount; ++Step)
			{
				const FSLFxParticle Particle = FSLFxFlight::Get(Burst, Index, FSLFxFlight::GetLengthSec(Burst) * Step / StepCount);
				if (!Particle.bAlive)
				{
					continue;
				}
				++PointCount;
				const FVector Place(Particle.Place);
				const FVector Half(Particle.Size / 2.0);
				OutsideCount += Bounds.IsInsideOrOn(Place - Half) && Bounds.IsInsideOrOn(Place + Half) ? 0 : 1;
				BuriedCount += Particle.Place.Z < -Burst.GroundHeight - 0.1f ? 1 : 0;
			}
		}
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Flight"));
	Log.AddRange(TEXT("Gepruefte Orte"), PointCount, TEXT(""), 10000.0, 1.0e7);
	Log.AddRange(TEXT("Ausserhalb des Umrisses"), OutsideCount, TEXT(""), 0.0, 0.0);
	Log.AddRange(TEXT("Unter dem Boden"), BuriedCount, TEXT(""), 0.0, 0.0);

	// Ein Stein ohne Luftwiderstand fällt wie im Schulbuch und springt danach niedriger.
	FSLFxBurst Stone;
	Stone.LifeSec = 10.0f;
	Stone.Axis = FVector3f(0.0f, 0.0f, 1.0f);
	Stone.CosSpread = 1.0f;
	Stone.MinSpeed = 500.0f;
	Stone.MaxSpeed = 500.0f;
	Stone.Drag = 0.01f;
	Stone.Lift = -981.0f;
	Stone.Bounce = 0.5f;
	Stone.StartSize = 1.0f;
	Stone.EndSize = 1.0f;
	Stone.Count = 1.0f;
	double FirstTop = 0.0;
	double SecondTop = 0.0;
	constexpr double FirstLandSec = 1.02;
	for (double Seconds = 0.0; Seconds < 1.5; Seconds += 0.005)
	{
		const double Height = FSLFxFlight::Get(Stone, 0, Seconds).Place.Z;
		(Seconds < FirstLandSec ? FirstTop : SecondTop) = FMath::Max(Seconds < FirstLandSec ? FirstTop : SecondTop, Height);
	}
	Log.AddTarget(TEXT("Erste Hoehe"), FirstTop, TEXT("cm"), 127.4, 0.02);
	Log.AddTarget(TEXT("Zweite Hoehe"), SecondTop, TEXT("cm"), 31.9, 0.05);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxClockTest, "SL.Render.028.Clock", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxClockTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	FStage Stage(*this);
	if (!Stage.bReady)
	{
		return false;
	}
	// Ein Feuer brennt länger als ein Umlauf der Uhr. Nie darf es dabei ausgehen oder springen.
	Stage.Fx->Start(SLFxTags::Fire_Barrel, FVector(500.0, 0.0, 0.0), FVector::UpVector);
	Stage.Run(3.0);
	const int32 FullCount = Stage.Fx->GetShown().Num();
	int32 LowCount = 0;
	double Longest = 0.0;
	constexpr double StepSec = 0.5;
	double ClockSec = 3.0;
	for (; ClockSec < FSLFxFlight::ClockWrapSec * 1.2; ClockSec += StepSec)
	{
		Stage.Fx->Update(Stage.View, StepSec);
		LowCount += Stage.Fx->GetShown().Num() == FullCount ? 0 : 1;
	}
	for (const USLFxBurstComponent* const Burst : Stage.Fx->GetShown())
	{
		const FSLFxBurst& Values = Burst->GetBurst();
		Longest = FMath::Max(Longest, FSLFxFlight::GetPassedSec(Values, FMath::Fmod(ClockSec, FSLFxFlight::ClockWrapSec)) / Values.LifeSec);
		TestTrue(TEXT("Beginn liegt im Umlauf"), Values.StartSec >= 0.0f && Values.StartSec < FSLFxFlight::ClockWrapSec);
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Clock"));
	Log.AddRange(TEXT("Schritte ohne volles Feuer"), LowCount, TEXT(""), 0.0, 0.0);
	Log.AddRange(TEXT("Laengste Laufzeit"), Longest, TEXT("Lebenszeiten"), 0.0, FSLFxFlight::CycleCount + 2.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLFxSmokeFlowTest, "SL.Render.028.SmokeFlow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFxSmokeFlowTest::RunTest(const FString& Parameters)
{
	using namespace SLFxTests;
	// Kleiner Würfel, sonst dauert der Test eine Minute. T_FxSmoke rechnet mit 128 Zellen je Kante.
	constexpr int32 Size = 40;
	constexpr int32 StepCount = 60;
	FSLSmokeSolver Solver(FSLSmokeBook::GetSmokeRecipe(), Size, StepCount);
	double MostDivergence = 0.0;
	for (int32 Step = 0; Step < StepCount; ++Step)
	{
		Solver.Step();
		MostDivergence = FMath::Max(MostDivergence, Solver.GetDivergence());
	}
	double Most = 0.0;
	double Total = 0.0;
	int32 BadCount = 0;
	for (const float Value : Solver.GetSmoke())
	{
		BadCount += FMath::IsFinite(Value) && Value >= -0.01f ? 0 : 1;
		Most = FMath::Max(Most, static_cast<double>(Value));
		Total += Value;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("SmokeFlow"));
	Log.AddRange(TEXT("Ungueltige Zellen"), BadCount, TEXT(""), 0.0, 0.0);
	Log.AddRange(TEXT("Quellen in der Stroemung"), MostDivergence, TEXT("Anteil"), 0.0, 0.05);
	Log.AddRange(TEXT("Dichteste Zelle"), Most, TEXT(""), 0.05, 10.0);
	Log.AddRange(TEXT("Gefuellter Anteil"), Total / (Size * Size * Size), TEXT(""), 0.001, 0.9);
	return true;
}

#endif
