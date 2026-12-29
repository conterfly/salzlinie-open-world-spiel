// Einzelner Baum, von Hand gesetzt. Für Wälder und Straßen nimmt man die PCG-Graphen, das ist viel billiger.
//
// Dicke Stämme halten Autos auf und melden den Aufprall, dünne bremsen wie ein Busch. Umstürzen kommt mit Modul 020.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SLPlantTypes.h"

#include "SLTree.generated.h"

class UStaticMeshComponent;
class USLBushComponent;
class USLVegetationDef;

UCLASS()
class SLWORLD_API ASLTree : public AActor
{
	GENERATED_BODY()

public:
	ASLTree();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Tauscht die Art. Baut den Baum sofort neu auf. */
	void SetSpecies(const USLVegetationDef* InSpecies);

	/** Tauscht das Exemplar. Eine zu große Nummer fängt wieder vorn an. */
	void SetVariant(ESLPlantHabit InHabit, int32 InVariantIndex);

	const USLVegetationDef* GetSpecies() const { return Species; }

	/** true, wenn der Stamm Autos aufhält. */
	bool StopsVehicles() const;

	UStaticMeshComponent* GetTrunk() const { return Trunk; }
	USLBushComponent* GetThinTrunk() const { return ThinTrunk; }

private:
	void Rebuild();

	/** Nur Baumarten, z. B. DA_Veg_CoastPine. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (SLRequired))
	TObjectPtr<const USLVegetationDef> Species;

	/** Wo der Baum aufgewachsen ist. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	ESLPlantHabit Habit = ESLPlantHabit::Open;

	/** Jede Art hat mehrere einzeln gewachsene Exemplare. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "15"))
	int32 VariantIndex = 0;

	/** Baum mit festem Stamm. */
	UPROPERTY(VisibleAnywhere, Category = "SL|Vegetation")
	TObjectPtr<UStaticMeshComponent> Trunk;

	/** Baum mit dünnem Stamm, genau eine Instanz. */
	UPROPERTY(VisibleAnywhere, Category = "SL|Vegetation")
	TObjectPtr<USLBushComponent> ThinTrunk;
};
