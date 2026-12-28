// Stand von Sonne und Mond. Reine Funktionen ohne Zustand.
//
// Achsen der Welt: Osten ist +X, Süden ist +Y, oben ist +Z.
// Uhrzeit ist die wahre Ortszeit, die Sonne steht also genau um 12 Uhr am höchsten.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "SLSunMath.generated.h"

UCLASS()
class SLRENDER_API USLSunMath : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** So weit dreht sich der Himmel in einer Stunde. */
	static constexpr double DegreesPerHour = 15.0;

	/**
	 * Einheitsvektor zur Sonne, Fehler unter 0,5 Grad.
	 * YearDay 1 ist der 1. Januar und darf über das Jahresende hinauslaufen. SolarHour liegt zwischen 0 und 24.
	 */
	UFUNCTION(BlueprintPure, Category = "SL|Light")
	static FVector GetSunDirection(double LatitudeDeg, int32 YearDay, double SolarHour);

	/** Einheitsvektor zum Mond. Vereinfacht läuft er auf der Bahn der Sonne. MoonAge01: 0 Neumond, 0,5 Vollmond. */
	UFUNCTION(BlueprintPure, Category = "SL|Light")
	static FVector GetMoonDirection(double LatitudeDeg, int32 YearDay, double SolarHour, double MoonAge01);

	/** Mondalter von 0 bis unter 1. */
	UFUNCTION(BlueprintPure, Category = "SL|Light")
	static double GetMoonAge01(double TotalDays, double StartAgeDays, double PeriodDays);

	/** Licht des Mondes im Verhältnis zum Vollmond. Der Halbmond hat nur rund ein Zehntel. */
	UFUNCTION(BlueprintPure, Category = "SL|Light")
	static double GetMoonLightShare01(double MoonAge01);

	/** Beleuchteter Anteil der Mondscheibe: 0 Neumond, 0,5 Halbmond, 1 Vollmond. */
	UFUNCTION(BlueprintPure, Category = "SL|Light")
	static double GetMoonLitShare01(double MoonAge01);

	/**
	 * Drehung des Sternenhimmels. In der eigenen Achse des Himmels ist X der Frühlingspunkt und Z der Himmelsnordpol,
	 * Y zeigt zur Rektaszension 270 Grad. Dreht sich je Tag 360,99 Grad, deshalb stehen im Sommer andere Sterne am Himmel als im Winter.
	 */
	UFUNCTION(BlueprintPure, Category = "SL|Light")
	static FQuat GetStarRotation(double LatitudeDeg, int32 YearDay, double SolarHour);

	/** Monat von 0 (Januar) bis 11. YearDay 1 ist der 1. Januar und darf über das Jahresende hinauslaufen. Jahre haben 365 Tage. */
	UFUNCTION(BlueprintPure, Category = "SL|Light")
	static int32 GetMonth(int32 YearDay);

	/** Höhe über dem Horizont zu einem Einheitsvektor. */
	UFUNCTION(BlueprintPure, Category = "SL|Light")
	static double GetHeightDeg(const FVector& Direction);

	/** Nächster Zeitpunkt, zu dem der Himmel um ein Vielfaches von StepDeg gedreht ist. */
	UFUNCTION(BlueprintPure, Category = "SL|Light")
	static double SnapHours(double TotalHours, double StepDeg);
};
