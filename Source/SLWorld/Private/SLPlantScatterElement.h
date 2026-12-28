// Ausführung des PCG-Knotens „SL Plants“: sammelt auf dem Game Thread, rechnet im Hintergrund.

#pragma once

#include "CoreMinimal.h"
#include "PCGContext.h"
#include "PCGElement.h"
#include "SLPlantSite.h"
#include "SLPlantTypes.h"

class FSLPlantScatter;
class UPCGSpatialData;

/** Alles, was die Rechnung braucht, vorab gesammelt. */
struct FSLPlantContext : public FPCGContext
{
	ESLPlantSet Set = ESLPlantSet::Woody;
	FBox2D Area = FBox2D(ForceInit);
	FSLPlantSite Site;
	TSharedPtr<const FSLPlantScatter> Scatter;
	FSoftObjectPath PitMesh;

	/** Gehört zu InputData und lebt so lange wie der Context. */
	const UPCGSpatialData* Surface = nullptr;
};

class FSLPlantScatterElement final : public IPCGElementWithCustomContext<FSLPlantContext>
{
public:
	/** Karte und Settings darf nur der Game Thread lesen, das Verteilen läuft im Hintergrund. */
	virtual bool CanExecuteOnlyOnMainThread(FPCGContext* Context) const override
	{
		return Context == nullptr || Context->CurrentPhase == EPCGExecutionPhase::PrepareData;
	}

	/** Das Ergebnis hängt auch von Straßen und Gebäuden ab, davon weiß der Zwischenspeicher von PCG nichts. */
	virtual bool IsCacheable(const UPCGSettings* InSettings) const override { return false; }
	virtual bool SupportsBasePointDataInputs(FPCGContext* InContext) const override { return true; }

protected:
	virtual bool PrepareDataInternal(FPCGContext* Context) const override;
	virtual bool ExecuteInternal(FPCGContext* Context) const override;
};
