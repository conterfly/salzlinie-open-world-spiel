// Messstand für die Fahrphysik (Modul 041): kleine Welt mit Straße, in der ein Auto ohne Spieler Messläufe fährt.

#pragma once

#include "CoreMinimal.h"
#include "SLTestGame.h"
#include "SLTypes.h"
#include "UObject/StrongObjectPtr.h"

class ASLCar;
class ASLVehicle;
class FAutomationTestBase;
class USLTestSurface;

/** Die Zeit läuft nur mit Tick und den Messläufen. Physik, Boden und Fahrzeug sind dieselben wie im Spiel. */
class FSLVehicleTestRig
{
public:
	struct FBraking
	{
		double DistanceM = 0.0;

		/** Stärkstes Eintauchen vorn. */
		double PitchDeg = 0.0;
	};

	struct FCornering
	{
		/** Größte Querbeschleunigung, bei der das Auto noch auf dem Kreis bleibt. */
		double MaxG = 0.0;

		/** Wankwinkel bei 0,8 g. */
		double RollDeg = 0.0;
	};

	explicit FSLVehicleTestRig(double FramesPerSec = 60.0);

	/** Asphalt in Höhe 0 am Nullpunkt. Nach +X ist die Fahrbahn LengthM lang und steigt um SlopePct, zu allen anderen Seiten reicht sie 100 m. */
	void AddRoad(double LengthM, double SlopePct = 0.0) const;

	/** Fester Quader, z. B. eine Mauer neben dem Auto. */
	AActor* AddBlock(const FVector& CenterCm, const FRotator& Rotation, const FVector& HalfSizeCm) const;

	/** Feste Wand quer zur Fahrbahn. */
	AActor* AddWall(double DistanceM) const;

	/** Überall dieser Untergrund, statt Modul 009 zu fragen. */
	void SetSurface(const FSLSurfaceState& Surface);

	/** Stellt ein Auto aus dem Code auf die Straße und lässt es sich setzen. nullptr mit Testfehler, wenn etwas fehlt. */
	ASLVehicle* SpawnVehicle(FAutomationTestBase& Test, const FVector& RoadM = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator);

	/** Ebenso ein fertiges Auto aus Modul 042, z. B. Salto_GT. */
	ASLCar* SpawnCar(FAutomationTestBase& Test, const FString& Name, const FVector& RoadM = FVector::ZeroVector);

	/** Ein Bild. */
	void Tick();
	void Run(double Seconds);

	/** Rechenzeit eines Bildes in ms, gemittelt über Seconds. */
	double MeasureFrameMs(double Seconds);

	/** Zeit aus dem Stand mit Vollgas. Unendlich, wenn das Auto das Tempo nicht erreicht. */
	double MeasureAccelSec(ASLVehicle& Vehicle, double ToKmh);

	/** Tempo nach dieser Zeit mit Vollgas. */
	double MeasureTopSpeedKmh(ASLVehicle& Vehicle, double Seconds);

	/** Beschleunigt, rollt bis FromKmh aus und bremst voll bis zum Stand. */
	FBraking MeasureBraking(ASLVehicle& Vehicle, double FromKmh);

	/** Fährt rechts herum im Kreis, immer schneller, bis das Auto die Spur verliert. */
	FCornering MeasureCornering(ASLVehicle& Vehicle, double RadiusM);

	UWorld& GetWorld() const { return *Game.GetWorld(); }
	FSLTestGame& GetGame() { return Game; }

	/** Tempo in Fahrtrichtung. */
	static double GetSpeedKmh(const ASLVehicle& Vehicle);
	static void Drive(const ASLVehicle& Vehicle, double Throttle, double Brake01 = 0.0, double Steer = 0.0, double Handbrake01 = 0.0);

private:
	/** Startet das Auto und lässt es ausfedern. false mit Testfehler, wenn ein Rad in der Luft hängt. */
	bool Settle(FAutomationTestBase& Test, ASLVehicle& Vehicle, const FVector& RoadCm, const FRotator& Rotation);

	FSLTestGame Game;
	TStrongObjectPtr<USLTestSurface> TestSurface;
	double FrameSec = 0.0;
};
