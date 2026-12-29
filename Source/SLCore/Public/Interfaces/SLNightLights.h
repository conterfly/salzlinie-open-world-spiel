// Schnittstelle ISLNightLights. Implementiert von Modul 027.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLNightLights.generated.h"

class AActor;

/** Scheinwerfer eines Fahrzeugs. */
UENUM(BlueprintType)
enum class ESLHeadlights : uint8
{
	Off,
	/** Abblendlicht */
	Low,
	/** Fernlicht */
	High
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLNightLights : public UInterface
{
	GENERATED_BODY()
};

/** Laternen, Fenster, Schilder und Scheinwerfer, dazu das Stromnetz, an dem sie hängen. */
class SLCORE_API ISLNightLights
{
	GENERATED_BODY()

public:
	/** true, sobald die Laternen an sind. Danach richten sich auch Autofahrer. */
	virtual bool IsDark() const = 0;

	/** Tageslicht an dieser Stelle in Lux. In Tunneln und Garagen dunkel, auch mittags. Ignored steht dabei nicht im Weg, z. B. das eigene Auto. */
	virtual double GetDaylightLx(const FVector& Place, const AActor* Ignored) const = 0;

	/** Name des Viertels im Stromnetz, z. B. PortHalden_03. */
	virtual FName GetPowerGroup(const FVector& Place) const = 0;

	/** false bei Stromausfall. */
	virtual bool HasPower(const FVector& Place) const = 0;

	/** Schaltet ein ganzes Viertel. false, wenn es das Viertel nicht gibt. */
	virtual bool SetPower(FName Group, bool bOn) = 0;

	/** Licht aller Lampen an dieser Stelle in Lux, ohne Schatten. Normal zeigt von der Fläche weg. Damit lässt sich fragen, ob man jemanden im Dunkeln sieht. */
	virtual double GetLampLx(const FVector& Place, const FVector& Normal) const = 0;

	/** Ein Haus mit ISLLitHouse ist im Spiel. Seine Lichter gehen mit ihm. */
	virtual void AddHouse(AActor& House) = 0;

	/** Schaltet die Scheinwerfer eines Fahrzeugs. Beim ersten Mal entstehen sie. */
	virtual void SetHeadlights(AActor& Vehicle, ESLHeadlights Mode) = 0;

	virtual ESLHeadlights GetHeadlights(const AActor& Vehicle) const = 0;
};
