// Stellt die Beleuchtung von Modul 021 in die geöffnete Karte.
//
// Konsolenbefehl im Editor: sl.Light.Setup

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLLightTool.generated.h"

class UWorld;

UCLASS()
class SLEDITOR_API USLLightTool : public UObject
{
	GENERATED_BODY()

public:
	/** Namen aller Actors mit eigenem Himmel, Sonne, Himmelslicht oder Nebel. Lampen zählen nicht. */
	static TArray<FString> FindForeignLights(UWorld& World);

	/**
	 * Legt BP_SkyRig und PostProcessBase an, soweit sie fehlen.
	 * false mit Grund, wenn fremde Lichter in der Karte stehen: Gelöscht wird nur von Hand.
	 */
	static bool SetUp(UWorld& World, UClass& SkyRigClass, FString& OutProblem);
};
