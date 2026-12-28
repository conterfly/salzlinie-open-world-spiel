// Straßennetz der geladenen Karte: nächste Spur, Wege und Ampeln. Anbieter von ISLRoadGraph.
//
//   const ISLRoadGraph* const Roads = USLServices::Find<ISLRoadGraph>(this);
//   const FSLLaneInfo Lane = Roads->GetNearestLane(GetActorLocation());
//
// Das Netz kommt aus ASLRoadNetwork und ist immer vollständig da, auch wenn die Straßen selbst nicht geladen sind.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLRoadGraph.h"
#include "SLRoadTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPtr.h"

#include "SLRoadGraphSubsystem.generated.h"

class FSLRoadGraph;
class USLRoadSettings;

UCLASS(Config = Game)
class SLWORLD_API USLRoadGraphSubsystem final : public UWorldSubsystem, public ISLRoadGraph
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	virtual FSLLaneInfo GetNearestLane(FVector Location) const override;

	/** Rechnet sofort. Für lange Wege im Spiel RequestRoute benutzen. */
	virtual TArray<FVector> FindRoute(FVector From, FVector To) const override;

	virtual void RequestRoute(FVector From, FVector To, TFunction<void(TArray<FVector>)> OnReady) const override;

	/** DA_RoadSettings. Fehlt es, gelten mit Warnung im Log die Standardwerte der Klasse. */
	static const USLRoadSettings& LoadSettings();

	/** Tauscht das ganze Netz aus. Laufende Suchen rechnen auf dem alten zu Ende. */
	void SetGraph(TSharedPtr<const FSLRoadGraph> InGraph);

	/** nullptr, solange die Karte kein Netz hat. */
	const TSharedPtr<const FSLRoadGraph>& GetGraph() const { return Graph; }

	/** Ampel an einem Arm einer Kreuzung in diesem Moment. None ohne Ampel. */
	ESLSignal GetSignal(const FGuid& JunctionId, int32 Arm) const;

	/** Zeit bis zum nächsten Wechsel irgendeiner Ampel dieser Kreuzung, 0 ohne Ampel. */
	double GetTimeToChangeSec(const FGuid& JunctionId) const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void RegisterService();

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLRoadSettings> SettingsAsset;

	TSharedPtr<const FSLRoadGraph> Graph;
};
