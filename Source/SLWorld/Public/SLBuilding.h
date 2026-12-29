// Ein Gebäude in der Karte. Zum Austauschen nur Building Def ändern.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLLitHouse.h"
#include "SLPartActor.h"

#include "SLBuilding.generated.h"

class UBoxComponent;
class USLBuildingDef;
class UTextRenderComponent;

/** Pivot ist die linke vordere Ecke am Boden. Die Schauseite zeigt nach +Y, das Haus liegt dahinter. */
UCLASS()
class SLWORLD_API ASLBuilding : public ASLPartActor, public ISLLitHouse
{
	GENERATED_BODY()

public:
	ASLBuilding();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	virtual TArray<FSLHouseWindows> GetWindows() const override;
	virtual TOptional<FTransform> GetSignPlace() const override;

	/** Vor FinishSpawning aufrufen, sonst danach RerunConstructionScripts. */
	void SetBuildingDef(const USLBuildingDef* NewDef) { BuildingDef = NewDef; }

	const USLBuildingDef* GetBuildingDef() const { return BuildingDef; }

	const UBoxComponent* GetBody() const { return Body; }

private:
	/** Ein einziger Quader statt vieler Teile: Daran bleibt niemand hängen. */
	void UpdateBody(const USLBuildingDef& Def, UPhysicalMaterial* Surface);

	void UpdateSign(const USLBuildingDef& Def, const TOptional<FTransform>& Place);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<const USLBuildingDef> BuildingDef;

	UPROPERTY(VisibleAnywhere, Category = "SL|Building")
	TObjectPtr<UBoxComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "SL|Building")
	TObjectPtr<UTextRenderComponent> SignText;
};
