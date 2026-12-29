// Eine Lichtquelle als Asset, z. B. DA_Light_StreetLED. Zahlen aus SourceData/027_Nachtlicht/SLLightDef.csv

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "SLLightProfile.h"

#include "SLLightDef.generated.h"

class UTextureLightProfile;

/** Wann eine Lampe brennt. */
UENUM(BlueprintType)
enum class ESLLightSwitch : uint8
{
	/** Von der Dämmerung bis zum Morgen */
	Night,
	/** Von der Dämmerung bis CloseHour, dann wieder ab OpenHour bis zum Morgen */
	Evening,
	/** Schaltet jemand von Hand, z. B. Scheinwerfer. Hängt nicht am Stromnetz. */
	Manual
};

/** Echte Messgrößen: Lichtstrom, Farbtemperatur, Leuchtdichte. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Light"))
class SLRENDER_API USLLightDef : public USLDefinition
{
	GENERATED_BODY()

public:
	/** Lichtstrom einer Lampe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "1000000"))
	float FluxLm = 1000.0f;

	/** Farbtemperatur. 2.000 ist gelbes Natriumlicht, 3.000 warmweiß, 6.000 Tageslicht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "1000", ClampMax = "15000"))
	float ColorKelvin = 3000.0f;

	/** Dahinter ist das Licht ganz weg. Knapp halten: Überlappen sich hunderte Lichter, rauscht MegaLights. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "1", ClampMax = "1000"))
	float RangeM = 25.0f;

	/** Halber Winkel des Lichtkegels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "1", ClampMax = "80"))
	float ConeDeg = 80.0f;

	/** Innerhalb dieses Winkels ist der Kegel gleich hell. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "80"))
	float InnerConeDeg = 80.0f;

	/** Größe der leuchtenden Fläche, macht Schatten weich. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "200"))
	float SourceRadiusCm = 5.0f;

	/** Leuchtdichte der sichtbaren Lampe in cd/m² */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "10000000"))
	float GlowCdM2 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch")
	ESLLightSwitch Switch = ESLLightSwitch::Night;

	/** Nur bei Evening. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0", ClampMax = "24"))
	float CloseHour = 23.0f;

	/** Nur bei Evening. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0", ClampMax = "24"))
	float OpenHour = 6.0f;

	/** So lange dauert es bis zur vollen Helligkeit. LED sofort, Natriumdampf Minuten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0", ClampMax = "600"))
	float WarmUpSec = 0.0f;

	/** Helligkeit direkt nach dem Einschalten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0", ClampMax = "1"))
	float StartShare01 = 1.0f;

	/** Nach einem Stromausfall muss eine heiße Entladungslampe erst abkühlen, bevor sie wieder zündet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0", ClampMax = "600"))
	float RestrikeSec = 0.0f;

	/** Anteil der Lampen, die flackern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Switch", meta = (ClampMin = "0", ClampMax = "1"))
	float FlickerShare01 = 0.0f;

	/** Entsteht aus SourceData/027_Nachtlicht/IES/<Name>.ies. Leer heißt: ein einfacher Kegel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Profile")
	TObjectPtr<UTextureLightProfile> ProfileTexture;

	/** Dieselben Werte für den Prozessor: für Tests und für die Frage, wie hell es irgendwo ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Profile")
	FSLLightProfile Profile;

	/** Lichtstrom der IES-Datei. FluxLm geteilt durch diesen Wert ergibt den Faktor auf das Profil. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Profile", meta = (ClampMin = "0", ClampMax = "1000000"))
	float ProfileFluxLm = 0.0f;

	bool HasProfile() const { return ProfileTexture != nullptr && ProfileFluxLm > 0.0f; }

	/** Lichtstärke in Kerzen in dieser Richtung, in den Achsen der Lampe. */
	double GetCdTowards(const FVector& LocalDirection) const;

	/** Beleuchtungsstärke in Lux auf einer Fläche, wie sie der Renderer rechnet, ohne Schatten. */
	double GetLx(const FTransform& Lamp, const FVector& Place, const FVector& Normal) const;
};
