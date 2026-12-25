// Entwirft ein Gebäude aus Bauteilen. Reine Logik ohne Actor und ohne Meshes.

#pragma once

#include "CoreMinimal.h"
#include "SLBuildingTypes.h"
#include "UObject/Object.h"

#include "SLFacadeBuilder.generated.h"

class USLBuildingDef;

struct FSLFacade
{
	TArray<FSLPlacedPart> Parts;

	/** Mitte der Schrift auf dem Ladenschild, X zeigt nach außen. Nur bei Gebäuden mit Laden. */
	TOptional<FTransform> Sign;
};

UCLASS()
class SLWORLD_API USLFacadeBuilder : public UObject
{
	GENERATED_BODY()

public:
	/** Gleiche Definition und gleicher Zufallswert ergeben immer dieselbe Liste. */
	static FSLFacade Build(const USLBuildingDef& Def, int32 Seed);

	/** Sucht Löcher und Überlappungen in Wänden, Giebeln und Dach. Leer, wenn alles dicht ist. */
	static TArray<FString> FindGaps(const USLBuildingDef& Def, const FSLFacade& Facade, double MaxGapCm);

	/** Beschreibt nur die Straßenseite. Zwei Gebäude mit gleichem Text sehen von vorn gleich aus. */
	static FString DescribeFront(const USLBuildingDef& Def, const FSLFacade& Facade);
};
