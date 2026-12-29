// Stromnetz einer Karte. Ein Actor je Karte, immer geladen: Der Zustand eines Viertels gilt auch für Zellen, die gerade nicht im Speicher sind.
//
// Dazu gehören die Lichter in der Ferne: ein Punkt je Laterne, damit die Stadt aus 10 km sichtbar ist.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "SLPowerGrid.generated.h"

class UInstancedStaticMeshComponent;
class USLNightLightSettings;

/** Ein Viertel. Alle Viertel zusammen bedecken die ganze Karte ohne Lücke. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLPowerGroup
{
	GENERATED_BODY()

	/** Z. B. PortHalden_03 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Power")
	FName Name;

	/** Am Rand der Karte liegt die Grenze weit draußen. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Power")
	FVector2D Min = FVector2D::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Power")
	FVector2D Max = FVector2D::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Power")
	int32 LightCount = 0;

	/** Obere und rechte Grenze gehören zum Nachbarn. */
	bool Contains(const FVector2D& Place) const { return Place.X >= Min.X && Place.X < Max.X && Place.Y >= Min.Y && Place.Y < Max.Y; }
};

/** Teilt Lichter in Viertel. Reine Rechnung ohne Actor. */
struct SLRENDER_API FSLPowerPlan
{
	/** So weit draußen liegt die Grenze der äußeren Viertel. */
	static constexpr double FarAwayCm = 1.0e8;

	/** Halbiert, bis kein Viertel mehr als MaxCount Lichter hat. Danach hat jedes mindestens halb so viele, außer es gibt insgesamt zu wenige. */
	static TArray<FSLPowerGroup> Split(TConstArrayView<FVector2D> Places, int32 MaxCount, const FString& Prefix);

	/** INDEX_NONE nur ohne Viertel. */
	static int32 Find(TConstArrayView<FSLPowerGroup> Groups, const FVector& Place);
};

/** Eine Laterne, wie sie aus der Ferne aussieht. */
USTRUCT()
struct SLRENDER_API FSLFarLamp
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Place = FVector::ZeroVector;

	/** Farbe mal Lichtstärke in cd. */
	UPROPERTY()
	FLinearColor ColorCd = FLinearColor::Black;
};

UCLASS(NotBlueprintable)
class SLRENDER_API ASLPowerGrid final : public AActor
{
	GENERATED_BODY()

public:
	/** Plätze in den Zahlen je Instanz. Gelesen in M_FarLight. */
	static constexpr int32 FarDataCount = 4;

	ASLPowerGrid();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#if WITH_EDITOR
	virtual bool CanChangeIsSpatiallyLoadedFlag() const override { return false; }

	/** Ersetzt Viertel und Fernlichter. */
	void SetUp(const TArray<FSLPowerGroup>& InGroups, const TArray<FSLFarLamp>& Lamps, const USLNightLightSettings& Settings);
#endif

	const TArray<FSLPowerGroup>& GetGroups() const { return Groups; }

	/** Punkte eines Viertels. nullptr, wenn es keine Laternen hat. */
	const UInstancedStaticMeshComponent* GetFarLights(int32 Group) const { return FarLights.IsValidIndex(Group) ? FarLights[Group].Get() : nullptr; }

	/** Es brennen die Lampen, deren Reihenfolge (FSLLampSwitch::GetDelay01) dazwischen liegt. Level01 sinkt bei Stromausfall auf 0. */
	void ShowFarLights(int32 Group, double FirstOrder01, double LastOrder01, double Level01);

private:
	UPROPERTY(VisibleAnywhere, Category = "SL|Power")
	TArray<FSLPowerGroup> Groups;

	/** Eine Komponente je Viertel, dann kostet ein Stromausfall nur eine Zahl. */
	UPROPERTY(VisibleAnywhere, Category = "SL|Power")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> FarLights;
};
