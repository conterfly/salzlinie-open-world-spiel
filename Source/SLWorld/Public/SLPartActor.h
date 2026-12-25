// Basis für Actors aus Bauteilen: ein Instanced Static Mesh je Teil.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SLBuildingTypes.h"
#include "UObject/SoftObjectPtr.h"

#include "SLPartActor.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;
class USLBuildingKit;

/** Zahlen je Instanz, gelesen in M_Facade und M_WindowInterior. */
enum class ESLPartData : uint8
{
	RoomSeed,
	UvOffsetU,
	UvOffsetV,
	ColorMix,
	Count
};

UCLASS(Abstract, Config = Game)
class SLWORLD_API ASLPartActor : public AActor
{
	GENERATED_BODY()

public:
	ASLPartActor();

	/** Bauteile, wie sie zuletzt angelegt wurden. */
	const TArray<TObjectPtr<UInstancedStaticMeshComponent>>& GetPartComponents() const { return PartComponents; }

	/** nullptr mit Warnung im Log, wenn DA_BuildingKit fehlt. Dann gelten Quader als Platzhalter. */
	const USLBuildingKit* LoadKit() const;

protected:
	/** Aussehen aller Teile eines Aufrufs von BuildParts. */
	struct FLook
	{
		ESLBuildingStyle Style = ESLBuildingStyle::Brick;
		float ColorMix01 = 0.0f;
		bool bCollision = false;
	};

	/** Ersetzt alle Bauteile. Nur aus OnConstruction aufrufen, dort hat der Editor die alten schon entfernt. */
	void BuildParts(const TArray<FSLPlacedPart>& Parts, const USLBuildingKit* Kit, const FLook& Look);

private:
	UInstancedStaticMeshComponent* AddPartComponent(FName Part, UStaticMesh& Mesh, const FLook& Look);

	static void ApplyMaterials(UInstancedStaticMeshComponent& Component, const USLBuildingKit& Kit, ESLBuildingStyle Style);

	/** Aus DefaultGame.ini, für alle abgeleiteten Klassen gleich. */
	UPROPERTY(GlobalConfig)
	TSoftObjectPtr<USLBuildingKit> KitAsset;

	/** Hält die Teile fest, damit sie mit der Karte gespeichert werden. */
	UPROPERTY(VisibleAnywhere, NonTransactional, TextExportTransient, DuplicateTransient, Category = "SL|Building")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> PartComponents;
};
