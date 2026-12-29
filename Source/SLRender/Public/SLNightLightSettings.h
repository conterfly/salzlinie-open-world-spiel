// Zahlen für das Nachtlicht (Modul 027): Dämmerungsschalter, Fenster, Stromnetz, Lichter in der Ferne.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLNightLightSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;
class USLLightDef;

/** Anteil heller Fenster zu einer vollen Stunde. Dazwischen wird gemischt. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLWindowHour
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "24"))
	float AtHour = 0.0f;

	/** Wohnungen */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "1"))
	float HomeShare01 = 0.0f;

	/** Schaufenster */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "1"))
	float ShopShare01 = 0.0f;
};

UCLASS(BlueprintType)
class SLRENDER_API USLNightLightSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Unter dieser Beleuchtung schalten die Laternen ein. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0", ClampMax = "1000"))
	float SwitchOnLx = 20.0f;

	/** Darüber schalten sie aus. Höher als SwitchOnLx, sonst flackern sie bei jeder Wolke. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0", ClampMax = "1000"))
	float SwitchOffLx = 35.0f;

	/** In dieser Zeit gehen alle Lampen nacheinander an. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0", ClampMax = "600"))
	float SwitchSpreadSec = 90.0f;

	/** Springt die Uhr weiter als das, z. B. beim Schlafen, brennt sofort alles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0.01", ClampMax = "24"))
	float JumpHours = 0.2f;

	/** Tagesablauf der Fenster, aufsteigend ab 0 Uhr. Kommt aus SourceData/027_Nachtlicht/SLWindowHours.csv. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Window", meta = (SLRequired, TitleProperty = "AtHour"))
	TArray<FSLWindowHour> WindowHours;

	/** Lichter je Viertel im Stromnetz. Größere Viertel werden geteilt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Power", meta = (ClampMin = "2", ClampMax = "2000"))
	int32 MaxGroupLightCount = 300;

	/** Name der Viertel in der Reihenfolge von Nordwest nach Südost, z. B. PortHalden_03. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Power", meta = (SLRequired))
	FString GroupPrefix = TEXT("PortHalden");

	/** Abstand der Laternen auf einer Straßenseite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Street", meta = (ClampMin = "5", ClampMax = "200"))
	float LampSpacingM = 28.0f;

	/** Vom Rand der Fahrbahn zum Mast. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Street", meta = (ClampMin = "10", ClampMax = "500"))
	float LampEdgeCm = 60.0f;

	/** Zwei Dreiecke mit M_FarLight. Ab welcher Entfernung der Lichtpunkt erscheint, steht in MI_FarLight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Far", meta = (SLRequired))
	TObjectPtr<UStaticMesh> FarMesh;

	/** Lampe über einem Schaufenster */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shop", meta = (SLRequired))
	TObjectPtr<USLLightDef> ShopLight;

	/** Lampe mit Schirm am Bügel, X zeigt zur Straße. Pivot ist die Mitte des Schilds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shop", meta = (SLRequired))
	TObjectPtr<UStaticMesh> ShopLampMesh;

	/** Leuchtrahmen um ein Ladenschild */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shop", meta = (SLRequired))
	TObjectPtr<USLLightDef> NeonLight;

	/** Rahmen aus Glasröhren, passend zum Ladenschild aus Modul 013. Pivot ist die Mitte des Schilds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shop", meta = (SLRequired))
	TObjectPtr<UStaticMesh> NeonMesh;

	/** Farben der Leuchtrahmen, jedes Schild nimmt eine davon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shop", meta = (SLRequired))
	TArray<TObjectPtr<UMaterialInterface>> NeonMaterials;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Headlight", meta = (SLRequired))
	TObjectPtr<USLLightDef> LowBeam;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Headlight", meta = (SLRequired))
	TObjectPtr<USLLightDef> HighBeam;

	/** Abblendlicht zeigt leicht nach unten: 0,57 Grad treffen bei 65 cm Höhe nach 65 m den Boden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Headlight", meta = (ClampMin = "0", ClampMax = "5"))
	float LowBeamDownDeg = 0.57f;

	/** Anteil heller Fenster zu dieser Uhrzeit. */
	double GetWindowShare01(double Hour, bool bShop) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
