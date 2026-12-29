// Abendlicht eines Hauses: Fenster nach Tagesablauf, Strahler über den Schaufenstern, Leuchtrahmen am Schild.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SLNightLight.h"

#include "SLWindowLightComponent.generated.h"

class UPrimitiveComponent;

/** Entsteht im Spiel an jedem Haus mit ISLLitHouse, siehe USLNightLightSubsystem::AddHouse. */
UCLASS(NotBlueprintable)
class SLRENDER_API USLWindowLightComponent final : public UActorComponent, public ISLNightLight
{
	GENERATED_BODY()

public:
	/** Lampe über dem Ladenschild, von seiner Mitte aus. SM_ShopLamp ist danach gebaut. */
	static constexpr double ShopLampOutCm = 55.0;
	static constexpr double ShopLampUpCm = 48.0;

	USLWindowLightComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual FVector GetLightPlace() const override;
	virtual double ShowWorld(const FSLLightWorld& World) override;

	/** Anteil heller Fenster, wie er gerade angezeigt wird. */
	double GetShownShare01(bool bShop) const { return bShop ? ShownShopShare01 : ShownHomeShare01; }

	/** Diese Nacht: Verschiebung der Zimmer, siehe FSLLampSwitch::IsRoomLit. */
	double GetRoomShift01() const { return RoomShift01; }

	/** Lage der Lampe zur Mitte des Schilds. */
	static FTransform GetShopLampPlace();

	/** 0 bei Stromausfall. */
	double GetPower01() const { return ShownPower01; }

private:
	/** Strahler und Leuchtrahmen. */
	void AddShopLights();

	struct FWindows
	{
		TWeakObjectPtr<UPrimitiveComponent> Component;
		bool bIsShop = false;
	};

	TArray<FWindows> Windows;

	double ShownHomeShare01 = 0.0;
	double ShownShopShare01 = 0.0;
	double RoomShift01 = 0.0;
	double ShownPower01 = 1.0;
};
