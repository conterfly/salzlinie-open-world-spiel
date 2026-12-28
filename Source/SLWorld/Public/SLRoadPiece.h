// Gemeinsame Basis von Straße und Kreuzung. Baut sich im Editor neu, sobald sich etwas geändert hat.
//
// Fahrbahn und Ränder sind eigene Static Meshes im Actor, im Spiel wird nichts mehr gerechnet.

#pragma once

#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SLRoadTypes.h"

#include "SLRoadPiece.generated.h"

class ASLRoadNetwork;
class UStaticMeshComponent;
class USLRoadSettings;
struct FSLRoadMesh;

UCLASS(Abstract)
class SLWORLD_API ASLRoadPiece : public AActor
{
	GENERATED_BODY()

public:
	ASLRoadPiece();

	/** Vermerkt den Neubau. Er folgt kurz nach der letzten Änderung, damit das Ziehen mit der Maus flüssig bleibt. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Meldet das Stück im Netz ab. */
	virtual void Destroyed() override;

	UStaticMeshComponent& GetRoadway() const { return *Roadway; }
	UStaticMeshComponent& GetEdges() const { return *Edges; }

#if WITH_EDITOR
	/** Baut sofort Mesh, Netz und Spuren. Mit bForce auch dann, wenn sich hier nichts geändert hat. */
	void Rebuild(bool bForce);

	/** false, wenn sich hier oder im Netz seit dem letzten Bau etwas geändert hat. */
	bool IsUpToDate(const USLRoadSettings& Settings) const;

protected:
	/** Rechnet alles neu und trägt sich ins Netz ein. Liefert den Schlüssel des neuen Stands. */
	virtual uint32 Build(ASLRoadNetwork& Network, const USLRoadSettings& Settings) PURE_VIRTUAL(ASLRoadPiece::Build, return 0;);

	/** Schlüssel des Stands, der jetzt im Actor eingestellt ist. */
	virtual uint32 MakeKey(const USLRoadSettings& Settings) const PURE_VIRTUAL(ASLRoadPiece::MakeKey, return 0;);

	void WriteMeshes(const FSLRoadMesh& RoadwayMesh, const FSLRoadMesh& EdgeMesh, FName Surface, const USLRoadSettings& Settings);

	/** Genau eine ZoneGraph-Form je Linie. */
	void WriteLanes(TConstArrayView<TArray<FVector>> Lines, FName ZoneProfile, const FSLRoadRules& Rules);
#endif

private:
#if WITH_EDITOR
	void WriteMesh(UStaticMeshComponent& Component, const FSLRoadMesh& Mesh, FName Surface, const USLRoadSettings& Settings);

	FTSTicker::FDelegateHandle PendingRebuild;
#endif

	/** Fahrbahn mit Markierung. */
	UPROPERTY(VisibleAnywhere, Category = "SL|Road")
	TObjectPtr<UStaticMeshComponent> Roadway;

	/** Gehwege und Leitplanken. */
	UPROPERTY(VisibleAnywhere, Category = "SL|Road")
	TObjectPtr<UStaticMeshComponent> Edges;

#if WITH_EDITORONLY_DATA
	/** Stand der Meshes. Kopien und Rückgängig übernehmen ihn nicht, dann entstehen die Meshes neu. */
	UPROPERTY(NonTransactional, DuplicateTransient, TextExportTransient)
	uint32 BuiltKey = 0;
#endif
};
