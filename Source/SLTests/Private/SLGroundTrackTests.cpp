// Tests für Modul 026: Fußabdrücke, Reifenspuren, Matsch an Schuhen, Büsche und wackelnde Stämme. Start über Tools/Test.ps1 -Filter SL.Render.026

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Interfaces/SLGroundTracks.h"
#include "Interfaces/SLPlantTouch.h"
#include "Misc/AutomationTest.h"
#include "SLBushComponent.h"
#include "SLFoliageInteractionSubsystem.h"
#include "SLMeasureLog.h"
#include "SLPlantMotion.h"
#include "SLPrintMap.h"
#include "SLServices.h"
#include "SLSurfaceTypes.h"
#include "SLTree.h"
#include "SLVegetationAssets.h"
#include "SLVegetationDef.h"
#include "SLVegetationSettings.h"
#include "SLVehicleTestRig.h"
#include "SLWetnessSettings.h"
#include "SLWetnessSubsystem.h"

namespace SLGroundTrackTests
{
	const TCHAR* const MeasureFolder = TEXT("026_Nasse-Oberflaechen");
	constexpr double SecPerMin = 60.0;

	/** Weg quer durch einen Abdruck, auf dem er tiefer als HalfCm ist. */
	double MeasureWidthCm(const FSLPrintMap& Prints, const FVector& Middle, const FVector& Side, double HalfCm)
	{
		constexpr double StepCm = 0.5;
		constexpr double ReachCm = 40.0;
		double WidthCm = 0.0;
		for (double Offset = -ReachCm; Offset <= ReachCm; Offset += StepCm)
		{
			WidthCm += Prints.GetDepthCm(Middle + Side * Offset) > HalfCm ? StepCm : 0.0;
		}
		return WidthCm;
	}

	/** Zeit, bis GetValue auf 0 ist. */
	double MeasureGoneSec(FSLPrintMap& Prints, const FSLPrintFading& Fading, TFunctionRef<double()> GetValue)
	{
		constexpr double StepSec = 0.5;
		constexpr double LimitSec = 7200.0;
		double Seconds = 0.0;
		while (GetValue() > 0.0 && Seconds < LimitSec)
		{
			Prints.Advance(StepSec, Fading);
			Seconds += StepSec;
		}
		return Seconds;
	}

	FGameplayTag GetSurfaceTag(const TCHAR* Name)
	{
		const FSLSurfaceType* const Type = FSLSurfaceTypes::GetAll().FindByPredicate([Name](const FSLSurfaceType& Item) { return FCString::Strcmp(Item.Name, Name) == 0; });
		return Type != nullptr ? Type->Tag : FGameplayTag();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLPrintShapeTest, "SL.Render.026.PrintShape", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLPrintShapeTest::RunTest(const FString& Parameters)
{
	using namespace SLGroundTrackTests;

	constexpr double SoleCm = 30.0;
	FSLPrintLook Deep;
	Deep.DepthCm = 2.0;
	FSLPrintMap Prints;
	Prints.MoveTo(FVector2D::ZeroVector);
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("PrintShape"));

	// Schuh: vorn breit, in der Mitte schmal, hinten rund.
	const FVector Foot(200.0, 100.0, 5.0);
	Prints.StampFoot(Foot, FVector::ForwardVector, SoleCm, /*bLeft*/ true, Deep);
	double LengthCm = 0.0;
	for (double Offset = -30.0; Offset <= 30.0; Offset += 0.5)
	{
		LengthCm += MeasureWidthCm(Prints, Foot + FVector(Offset, 0.0, 0.0), FVector::RightVector, 0.5) > 0.0 ? 0.5 : 0.0;
	}
	Log.AddTarget(TEXT("Laenge eines Schuhs"), LengthCm, TEXT("cm"), SoleCm, 0.12);
	const double BallCm = MeasureWidthCm(Prints, Foot + FVector(7.0, 0.0, 0.0), FVector::RightVector, 0.5);
	const double ArchCm = MeasureWidthCm(Prints, Foot + FVector(-3.0, 0.0, 0.0), FVector::RightVector, 0.5);
	const double HeelCm = MeasureWidthCm(Prints, Foot + FVector(-10.0, 0.0, 0.0), FVector::RightVector, 0.5);
	Log.AddRange(TEXT("Breite am Ballen"), BallCm, TEXT("cm"), 8.0, 12.5);
	Log.AddRange(TEXT("Breite der Ferse"), HeelCm, TEXT("cm"), 5.0, 9.5);
	TestTrue(TEXT("Der Mittelfuss ist am schmalsten"), ArchCm < BallCm && ArchCm < HeelCm);

	// Reifen: so breit wie der Reifen, mit Profil, und ohne Loch zwischen zwei Stücken.
	constexpr double TireCm = 22.0;
	const FVector Joint(-200.0, -300.0, 0.0);
	const FVector Ahead(100.0, 0.0, 0.0);
	Prints.StampTire(Joint - Ahead, Joint, TireCm, 0.0, Deep);
	Prints.StampTire(Joint, Joint + Ahead, TireCm, Ahead.X, Deep);
	Log.AddTarget(TEXT("Breite einer Reifenspur"), MeasureWidthCm(Prints, Joint, FVector::RightVector, 0.5), TEXT("cm"), TireCm, 0.15);
	double LowestCm = Deep.DepthCm;
	double HighestCm = 0.0;
	for (double Offset = -90.0; Offset <= 90.0; Offset += 1.0)
	{
		const double DepthCm = Prints.GetDepthCm(Joint + FVector(Offset, 5.0, 0.0));
		LowestCm = FMath::Min(LowestCm, DepthCm);
		HighestCm = FMath::Max(HighestCm, DepthCm);
	}
	Log.AddRange(TEXT("Flachste Stelle der Spur"), LowestCm, TEXT("cm"), 0.5, 1.6);
	Log.AddTarget(TEXT("Tiefste Stelle der Spur"), HighestCm, TEXT("cm"), Deep.DepthCm, 0.05);

	// Matsch aus dem ersten Stock erscheint nicht im Erdgeschoss, wandernde Kamera lässt alles liegen.
	FSLPrintLook Dirty;
	Dirty.Mud01 = 0.8;
	const FVector Upstairs(0.0, 500.0, 330.0);
	Prints.StampFoot(Upstairs, FVector::ForwardVector, SoleCm, /*bLeft*/ false, Dirty);
	const FVector Heel = Upstairs - FVector(10.0, 0.0, 0.0);
	TestTrue(TEXT("Matsch im ersten Stock"), Prints.GetMud01(Heel) > 0.5);
	TestEqual(TEXT("Im Erdgeschoss ist es sauber"), Prints.GetMud01(FVector(Heel.X, Heel.Y, 5.0)), 0.0);
	Prints.MoveTo(FVector2D(1500.0, 0.0));
	TestTrue(TEXT("Kamera 15 m weiter, der Abdruck liegt noch da"), Prints.GetMud01(Heel) > 0.5);
	Prints.MoveTo(FVector2D(9000.0, 0.0));
	Prints.MoveTo(FVector2D::ZeroVector);
	TestEqual(TEXT("Nach einer weiten Reise ist er weg"), Prints.GetMud01(Heel), 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLPrintFadeTest, "SL.Render.026.PrintFade", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLPrintFadeTest::RunTest(const FString& Parameters)
{
	using namespace SLGroundTrackTests;

	const FVector Place(0.0, 0.0, 0.0);
	const FVector Heel(-10.0, 0.0, 0.0);
	const auto MakeMap = [&Place](const FSLPrintLook& Look)
	{
		TUniquePtr<FSLPrintMap> Map = MakeUnique<FSLPrintMap>();
		Map->MoveTo(FVector2D::ZeroVector);
		Map->StampFoot(Place, FVector::ForwardVector, 30.0, /*bLeft*/ true, Look);
		return Map;
	};
	FSLPrintLook Deep;
	Deep.DepthCm = FSLPrintMap::DeepCm;
	FSLPrintLook Muddy;
	Muddy.Mud01 = 1.0;
	FSLPrintLook Black;
	Black.Rubber01 = 1.0;
	FSLPrintFading Fading;
	Fading.DepthSec = 20.0 * SecPerMin;
	Fading.MudSec = 15.0 * SecPerMin;
	Fading.RubberSec = 45.0 * SecPerMin;

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("PrintFade"));
	const auto MeasureMin = [&Log, &Fading, &Heel](const TCHAR* Label, FSLPrintMap& Map, double (FSLPrintMap::*GetValue)(const FVector&) const, double TargetMin)
	{
		Log.AddTarget(Label, MeasureGoneSec(Map, Fading, [&Map, GetValue, &Heel]() { return (Map.*GetValue)(Heel); }) / SecPerMin, TEXT("min"), TargetMin, 0.08);
	};
	MeasureMin(TEXT("Tiefer Abdruck verschwindet"), *MakeMap(Deep), &FSLPrintMap::GetDepthCm, 20.0);
	MeasureMin(TEXT("Matsch verschwindet"), *MakeMap(Muddy), &FSLPrintMap::GetMud01, 15.0);
	MeasureMin(TEXT("Gummi verschwindet"), *MakeMap(Black), &FSLPrintMap::GetRubber01, 45.0);

	// Flache Abdrücke sind früher weg, und nach dem Verblassen bleibt kein Rest im Bild.
	FSLPrintLook Shallow;
	Shallow.DepthCm = 0.6;
	const TUniquePtr<FSLPrintMap> Map = MakeMap(Shallow);
	Log.AddTarget(TEXT("Flacher Abdruck verschwindet"), MeasureGoneSec(*Map, Fading, [&Map, &Heel]() { return Map->GetDepthCm(Heel); }) / SecPerMin, TEXT("min"), 4.0, 0.15);
	// Der Ballen ist etwas tiefer als die Ferse und braucht noch einen Moment.
	for (int32 Step = 0; Step < 120; ++Step)
	{
		Map->Advance(0.5, Fading);
	}
	Map->TakeChanges();
	Map->Advance(1.0, Fading);
	TestEqual(TEXT("Ein leeres Bild wird nicht neu geladen"), Map->TakeChanges().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLMudCarryTest, "SL.Render.026.MudCarry", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLMudCarryTest::RunTest(const FString& Parameters)
{
	using namespace SLGroundTrackTests;

	FSLVehicleTestRig Rig;
	Rig.AddRoad(50.0);
	USLWetnessSubsystem* const Wetness = Rig.GetWorld().GetSubsystem<USLWetnessSubsystem>();
	const USLWetnessSettings& Settings = USLWetnessSubsystem::LoadSettings();
	if (!TestNotNull(TEXT("USLWetnessSubsystem"), Wetness) || Settings.Soils.IsEmpty())
	{
		AddError(TEXT("DA_WetnessSettings fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	// Die leere Testwelt startet kein Spiel, deshalb von Hand.
	Wetness->OnWorldBeginPlay(Rig.GetWorld());
	Wetness->Update(FVector::ZeroVector, 0.0);
	ISLGroundTracks* const Tracks = USLServices::Find<ISLGroundTracks>(&Rig.GetWorld());
	TestTrue(TEXT("USLWetnessSubsystem nimmt die Spuren an"), Tracks == Cast<ISLGroundTracks>(Wetness));

	const FSLSurfaceState Asphalt;
	FSLSurfaceState Mud;
	Mud.Type = GetSurfaceTag(TEXT("Mud"));
	Mud.SoftDepthCm = 20.0f;
	Mud.MoisturePct = 95.0f;
	const AActor& Walker = *Rig.GetWorld().SpawnActor<AActor>();
	const auto Step = [&Walker, Tracks](double X, const FSLSurfaceState& Ground, float SinkCm)
	{
		FSLFootprint Print;
		Print.Place = FVector(X, 0.0, 0.0);
		Print.Forward = FVector::ForwardVector;
		Print.LengthCm = 30.0f;
		Print.SinkCm = SinkCm;
		Print.bLeft = true;
		Print.Owner = &Walker;
		Tracks->AddFootprint(Print, Ground);
	};
	const auto GetMud01 = [Wetness](double X) { return Wetness->GetPrints().GetMud01(FVector(X - 10.0, 0.0, 0.0)); };

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("MudCarry"));
	Step(-500.0, Asphalt, 0.0f);
	TestEqual(TEXT("Saubere Schuhe hinterlassen nichts"), GetMud01(-500.0), 0.0);
	Step(-400.0, Mud, 4.0f);
	Log.AddTarget(TEXT("Tiefe im Matsch"), Wetness->GetPrints().GetDepthCm(FVector(-410.0, 0.0, 0.0)), TEXT("cm"), 4.0, 0.05);
	Log.AddRange(TEXT("Matsch am Schuh"), Wetness->GetSoleMud01(Walker, 0), TEXT("Anteil"), 0.9, 1.0);

	// Auf der Straße wird jeder Abdruck blasser, bis der Schuh sauber ist.
	double Last01 = 1.0;
	int32 SeenCount = 0;
	for (int32 Index = 0; Index < 40; ++Index)
	{
		const double X = -300.0 + 40.0 * Index;
		Step(X, Asphalt, 0.0f);
		const double Mud01 = GetMud01(X);
		TestTrue(TEXT("Kein Abdruck ist kraeftiger als der davor"), Mud01 <= Last01 + 0.001);
		SeenCount += Mud01 > 0.0 ? 1 : 0;
		Last01 = Mud01;
	}
	Log.AddRange(TEXT("Schmutzige Schritte auf Asphalt"), SeenCount, TEXT(""), Settings.MudStepCount * 0.6, Settings.MudStepCount * 1.6);
	TestEqual(TEXT("Danach ist der Schuh sauber"), Wetness->GetSoleMud01(Walker, 0), 0.0);

	// Reifen: Beim Rutschen bleibt Gummi liegen, beim Rollen nicht, auf nasser Straße auch nicht.
	const auto Roll = [&Walker, Tracks](double Y, float Slip01, const FSLSurfaceState& Ground)
	{
		FSLTireTrack Track;
		Track.From = FVector(0.0, Y, 0.0);
		Track.To = FVector(100.0, Y, 0.0);
		Track.WidthCm = 22.0f;
		Track.Slip01 = Slip01;
		Track.Owner = &Walker;
		Track.Wheel = 7;
		Tracks->AddTire(Track, Ground);
	};
	FSLSurfaceState WetAsphalt;
	WetAsphalt.WetnessPct = 100.0f;
	Roll(300.0, 1.0f, Asphalt);
	Roll(400.0, 0.02f, Asphalt);
	Roll(500.0, 1.0f, WetAsphalt);
	const auto GetRubber01 = [Wetness](double Y) { return Wetness->GetPrints().GetRubber01(FVector(50.0, Y, 0.0)); };
	Log.AddRange(TEXT("Gummi bei blockierten Raedern"), GetRubber01(300.0), TEXT("Anteil"), 0.6, 1.0);
	TestEqual(TEXT("Ein rollendes Rad hinterlaesst nichts"), GetRubber01(400.0), 0.0);
	TestEqual(TEXT("Auf nasser Strasse bleibt kein Gummi"), GetRubber01(500.0), 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLPlantTouchTest, "SL.Render.026.PlantTouch", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLPlantTouchTest::RunTest(const FString& Parameters)
{
	using namespace SLGroundTrackTests;

	const USLVegetationDef* const Bush = FSLVegetationAssets::LoadSpecies(TEXT("Oleander"));
	UStaticMesh* const Mesh = Bush != nullptr && !Bush->OpenMeshes.IsEmpty() ? Bush->OpenMeshes[0].LoadSynchronous() : nullptr;
	if (Mesh == nullptr)
	{
		AddError(TEXT("SM_Veg_Oleander_01 fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	FSLVehicleTestRig Rig;
	Rig.AddRoad(50.0);
	UWorld& World = Rig.GetWorld();
	AActor* const Garden = World.SpawnActor<AActor>();
	USLBushComponent* const Bushes = NewObject<USLBushComponent>(Garden);
	Bushes->SetStaticMesh(Mesh);
	Garden->SetRootComponent(Bushes);
	Bushes->RegisterComponent();
	const FVector Foot(300.0, 200.0, 0.0);
	// Der Garten steht im Nullpunkt, deshalb gilt der Platz auch in der Welt.
	const int32 Index = Bushes->AddInstance(FTransform(FRotator(0.0, 40.0, 0.0), Foot, FVector(1.5)));

	USLFoliageInteractionSubsystem* const Subsystem = World.GetSubsystem<USLFoliageInteractionSubsystem>();
	if (!TestNotNull(TEXT("USLFoliageInteractionSubsystem"), Subsystem))
	{
		return false;
	}
	// Die leere Testwelt startet kein Spiel, deshalb von Hand.
	Subsystem->OnWorldBeginPlay(World);
	ISLPlantTouch* const Plants = USLServices::Find<ISLPlantTouch>(&World);
	TestTrue(TEXT("USLFoliageInteractionSubsystem antwortet"), Plants == Cast<ISLPlantTouch>(Subsystem));
	const FVector Middle = Foot + FRotator(0.0, 40.0, 0.0).RotateVector(FVector(FVector2D(Mesh->GetBoundingBox().GetCenter()), 0.0) * 1.5);
	const double HalfCm = Mesh->GetBoundingBox().GetExtent().X * 1.5;
	const FVector Outward = FRotator(0.0, 40.0, 0.0).RotateVector(FVector::ForwardVector);
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("PlantTouch"));
	const float Core01 = Plants->GetThicket01(*Bushes, Index, Middle);
	const float Edge01 = Plants->GetThicket01(*Bushes, Index, Middle + Outward * HalfCm);
	Log.AddTarget(TEXT("Bremsung in der Mitte"), Core01, TEXT("Anteil"), 0.85, 0.02);
	Log.AddTarget(TEXT("Bremsung am Rand"), Edge01, TEXT("Anteil"), 0.2, 0.02);
	float Last01 = 1.0f;
	for (double Share = 0.0; Share <= 1.0; Share += 0.05)
	{
		const float Held01 = Plants->GetThicket01(*Bushes, Index, Middle + Outward * HalfCm * Share);
		TestTrue(TEXT("Nach aussen wird der Busch lockerer"), Held01 <= Last01);
		Last01 = Held01;
	}
	const ASLTree* const Tree = World.SpawnActor<ASLTree>(FVector(0.0, 900.0, 0.0), FRotator::ZeroRotator);
	TestEqual(TEXT("Ein Baumstamm ist kein Gestruepp"), Plants->GetThicket01(*Cast<UPrimitiveComponent>(Tree->GetRootComponent()), 0, Foot), 0.0f);

	// Ein Mensch schiebt Zweige vor sich her. Bleibt er stehen, schwingen sie über und kommen zur Ruhe.
	constexpr double StepSec = 1.0 / 60.0;
	constexpr double SpeedCmPerSec = 300.0;
	FSLPlantMotion Motion;
	FSLPlantPusher Walker = { 2, FVector::ZeroVector, 34.0 };
	double LagCm = 0.0;
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		Walker.Place.X += SpeedCmPerSec * StepSec;
		Motion.Advance(StepSec, FVector::ZeroVector, { Walker });
		LagCm = FMath::Max(LagCm, FMath::Abs(Motion.GetPush(0).R - Walker.Place.X));
	}
	Log.AddRange(TEXT("Zweige weichen im Gehen vom Koerper ab"), LagCm, TEXT("cm"), 0.0, 17.5);
	double OverCm = 0.0;
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		Motion.Advance(StepSec, FVector::ZeroVector, { Walker });
		OverCm = FMath::Max(OverCm, Motion.GetPush(0).R - Walker.Place.X);
	}
	Log.AddRange(TEXT("Nachschwingen beim Anhalten"), OverCm, TEXT("cm"), 1.0, 17.5);
	Log.AddRange(TEXT("Zwei Sekunden spaeter"), FMath::Abs(Motion.GetPush(0).R - Walker.Place.X), TEXT("cm"), 0.0, 0.5);
	TestEqual(TEXT("Freie Plaetze sind leer"), Motion.GetPush(1).A, 0.0f);

	// Stoß gegen den Stamm: Die Krone schwingt hin und her und steht nach 3 s.
	Motion.Bump(FVector2D(100.0, 0.0), FVector2D(1.0, 0.0), 500.0);
	double MinCm = 0.0;
	double MaxCm = 0.0;
	for (int32 Frame = 0; Frame < 180; ++Frame)
	{
		Motion.Advance(StepSec, FVector::ZeroVector, {});
		MinCm = FMath::Min(MinCm, Motion.GetShake().B);
		MaxCm = FMath::Max(MaxCm, Motion.GetShake().B);
	}
	Log.AddRange(TEXT("Ausschlag der Krone nach einem Laeufer"), MaxCm, TEXT("cm"), 2.5, 5.0);
	TestTrue(TEXT("Sie schwingt auch zurueck"), MinCm < -1.0);
	Motion.Advance(StepSec, FVector::ZeroVector, {});
	TestEqual(TEXT("Danach steht der Baum still"), Motion.GetShake().B, 0.0f);
	return true;
}

#endif
