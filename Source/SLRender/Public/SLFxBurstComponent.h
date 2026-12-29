// Zeichnet eine Ladung Teilchen. Liegt im Vorrat von USLFxSubsystem und wird immer wieder benutzt.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "SLFxBurst.h"

#include "SLFxBurstComponent.generated.h"

class UMaterialInterface;
class UStaticMesh;

/** Das Mesh besteht nur aus Vierecken am selben Punkt, ihren Flug rechnet das Material. Tickt nicht. */
UCLASS()
class SLRENDER_API USLFxBurstComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	/** Vierecke je Mesh, aufsteigend. SM_Fx_8 und so weiter werden mit diesen Zahlen gebaut. */
	static constexpr int32 QuadCounts[] = { 8, 32, 128 };

	USLFxBurstComponent();

	void Play(const FSLFxBurst& InBurst, const FVector& Place, UStaticMesh& Mesh, UMaterialInterface& Material);

	/** Lässt einen laufenden Effekt ausklingen. */
	void StopAt(double ClockSec);

	/** Verschiebt den Beginn um ganze Umläufe, damit die Zeit klein bleibt. Am Bild ändert sich nichts. */
	void Rebase(double ClockSec);

	void Hide();

	/** Lässt einen Teil der Teilchen weg, 1 = alle da. Die übrigen fliegen weiter wie bisher. */
	void SetKeep01(double Keep01);

	const FSLFxBurst& GetBurst() const { return Burst; }

	/** Umriss der ganzen Bahn. Ohne ihn verschwänden die Teilchen, sobald ihre Quelle aus dem Bild ist. */
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;

private:
	/** Schreibt Burst in Custom Primitive Data. */
	void Send();

	FSLFxBurst Burst;
	FBox LocalBox = FBox(FVector(-1.0), FVector(1.0));
};
