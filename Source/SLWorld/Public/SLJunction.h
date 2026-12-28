// Eine Kreuzung mit beliebig vielen Armen. Baut Fläche, Überwege, Abbiegespuren, Vorfahrt und Ampeln.

#pragma once

#include "CoreMinimal.h"
#include "SLRoadPiece.h"

#include "SLJunction.generated.h"

class ASLRoadSpline;
class ASLTrafficLight;
class USLRoadType;
struct FSLJunctionShape;

/** Ein Arm, wie er im Editor eingestellt wird. */
USTRUCT(BlueprintType)
struct FSLJunctionArmSetup
{
	GENERATED_BODY()

	/** Richtung vom Mittelpunkt nach außen, relativ zur Drehung der Kreuzung. Im Uhrzeigersinn, 0 ist die X-Achse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "-360", ClampMax = "360", Units = "deg"))
	float YawDeg = 0.0f;

	/** Leer gilt DefaultType aus DA_RoadSettings. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road")
	TObjectPtr<USLRoadType> RoadType;

	/** Nur bei Einbahnstraßen: Der Verkehr kommt hier an, statt hier wegzufahren. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road")
	bool bInbound = false;

	/** Gehweg an der Ecke bis zum nächsten Arm im Uhrzeigersinn. Aus, wenn ein Baublock seinen Gehweg mitbringt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road")
	bool bSidewalk = true;
};

/** Immer waagerecht, nur die Drehung um die Hochachse zählt. */
UCLASS()
class SLWORLD_API ASLJunction : public ASLRoadPiece
{
	GENERATED_BODY()

public:
	ASLJunction();

	virtual void Destroyed() override;

	/** Weltkoordinaten, Arme nach Richtung sortiert. */
	FSLJunctionRecord MakeRecord(const USLRoadSettings& Settings) const;

	/** Ampeln dieser Kreuzung, sie hängen am Actor. */
	TArray<ASLTrafficLight*> FindLights() const;

#if WITH_EDITOR
	/** Für Werkzeuge. Danach Rebuild aufrufen. */
	void SetUp(const TArray<FSLJunctionArmSetup>& InArms, bool bInHasLights, float InLightOffsetSec);

protected:
	virtual uint32 Build(ASLRoadNetwork& Network, const USLRoadSettings& Settings) override;
	virtual uint32 MakeKey(const USLRoadSettings& Settings) const override;
#endif

private:
#if WITH_EDITOR
	/** Straßen, die bisher angeschlossen waren, kommen mit. */
	void MoveRoads(const FSLJunctionRecord& Old, const FSLJunctionRecord& New, const FSLRoadRules& Rules);

	/** Stellt an jede Haltelinie genau eine Ampel. */
	void PlaceLights(const FSLJunctionRecord& Record, const FSLJunctionShape& Shape, const USLRoadSettings& Settings);
#endif

	UPROPERTY(EditAnywhere, Category = "SL|Road", meta = (TitleProperty = "YawDeg"))
	TArray<FSLJunctionArmSetup> Arms;

	UPROPERTY(EditAnywhere, Category = "SL|Light")
	bool bHasLights = false;

	/** Verschiebt das Ampelprogramm gegenüber den anderen Kreuzungen, z. B. für eine grüne Welle. */
	UPROPERTY(EditAnywhere, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "600", Units = "s", EditCondition = "bHasLights"))
	float LightOffsetSec = 0.0f;
};
