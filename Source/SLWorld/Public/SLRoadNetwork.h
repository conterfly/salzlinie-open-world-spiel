// Das Straßennetz einer Karte. Ein Actor je Karte, immer geladen, damit Wegsuche und Ampeln auch ohne geladene Straßen gehen.
//
// Straßen und Kreuzungen melden sich im Editor selbst an und ab. Der Actor entsteht mit der ersten Straße.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SLRoadGraphData.h"
#include "SLRoadTypes.h"

#include "SLRoadNetwork.generated.h"

struct FSLRoadSocket;

UCLASS(NotBlueprintable)
class SLWORLD_API ASLRoadNetwork final : public AActor
{
	GENERATED_BODY()

public:
	ASLRoadNetwork();

	virtual void PostRegisterAllComponents() override;

	const FSLRoadGraphData& GetData() const { return Data; }

#if WITH_EDITOR
	virtual bool CanChangeIsSpatiallyLoadedFlag() const override { return false; }

	/** Solange ein FBatch lebt, sammelt das Netz Änderungen. Erst danach rechnet es, und zwar einmal. */
	class SLWORLD_API FBatch
	{
	public:
		explicit FBatch(ASLRoadNetwork& InNetwork);
		~FBatch();
		UE_NONCOPYABLE(FBatch);

	private:
		ASLRoadNetwork& Network;
	};

	/** nullptr, wenn die Karte noch kein Netz hat. */
	static ASLRoadNetwork* Find(UWorld& World);

	/** nullptr nur, wenn der Editor keinen Actor anlegen kann. */
	static ASLRoadNetwork* FindOrCreate(UWorld& World);

	/** Trägt eine Straße oder Kreuzung ein oder ersetzt sie. */
	void Set(const FSLRoadRecord& Road);
	void Set(const FSLJunctionRecord& Junction);

	void Remove(const FGuid& Id);

	/** true, wenn das Netz genau diesen Stand kennt. */
	bool Contains(const FGuid& Id, uint32 Key) const;

	/** Freie Anschlüsse im Umkreis. Was zu ExceptOwner gehört, zählt nicht mit und belegt auch nichts. */
	TArray<FSLRoadSocket> FindFreeSockets(const FVector& Location, double RadiusCm, const FGuid& ExceptOwner) const;

	/** Baut Spuren, Übergänge und Vorfahrt neu. */
	void Rebuild();

	const TArray<FSLRoadRecord>& GetRoads() const { return Roads; }
	const TArray<FSLJunctionRecord>& GetJunctions() const { return Junctions; }
#endif

private:
	/** Übergibt das Netz dem Subsystem. */
	void Publish();

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TArray<FSLRoadRecord> Roads;

	UPROPERTY()
	TArray<FSLJunctionRecord> Junctions;

	int32 BatchDepth = 0;
	bool bIsDirty = false;
#endif

	UPROPERTY()
	FSLRoadGraphData Data;
};
