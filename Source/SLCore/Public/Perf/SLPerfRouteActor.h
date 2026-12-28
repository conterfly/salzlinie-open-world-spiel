// Führt eine Kamera über die Strecke einer Messroute und zeigt sie im Editor als Spline.
//
// Strecke ändern: Actor in die Karte ziehen, Route wählen, „Load Points“ drücken, Punkte verschieben, „Save Points“ drücken,
// Asset speichern und den Actor wieder löschen. Die Messung selbst stellt sich ihren Actor selbst auf.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "SLPerfRouteActor.generated.h"

class USLPerfRoute;
class USplineComponent;

UCLASS()
class SLCORE_API ASLPerfRouteActor : public AActor
{
	GENERATED_BODY()

public:
	ASLPerfRouteActor();

	/** Übernimmt die Strecke der Route. false, wenn sie weniger als 3 Punkte hat. */
	bool SetRoute(USLPerfRoute& InRoute);

	/** Ort und Blickrichtung der Kamera. Share01 läuft von 0 bis 1 einmal herum, mit gleichbleibendem Tempo. */
	FTransform GetCamera(double Share01) const;

	/** Länge eines Umlaufs. */
	double GetLengthCm() const;

private:
	/** Holt die Punkte aus dem Asset in den Spline. */
	UFUNCTION(CallInEditor, Category = "SL|Route")
	void LoadPoints();

	/** Schreibt die Punkte des Splines ins Asset. Das Asset danach speichern. */
	UFUNCTION(CallInEditor, Category = "SL|Route")
	void SavePoints();

	UPROPERTY(VisibleAnywhere, Category = "SL|Route")
	TObjectPtr<USplineComponent> Spline;

	UPROPERTY(EditAnywhere, Category = "SL|Route")
	TObjectPtr<USLPerfRoute> Route;
};
