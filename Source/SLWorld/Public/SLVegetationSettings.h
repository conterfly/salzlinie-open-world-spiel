// Regeln für die ganze Vegetation. Asset: /Game/SL/World/015_Vegetation/DA_VegetationSettings
//
// Nach einer Änderung an Arten, Dichte oder Abständen Tools/BuildVegetation.ps1 ausführen, sonst stehen die alten Bäume noch in der Karte.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SLPlantTypes.h"

#include "SLVegetationSettings.generated.h"

class UMaterialParameterCollection;
class UStaticMesh;
class UTextureRenderTarget2D;
class USLVegetationDef;

UCLASS(BlueprintType)
class SLWORLD_API USLVegetationSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	FSLPlantRules MakeRules() const;

	/** Alle Arten der Liste, leere Einträge fehlen. */
	TArray<FSLPlantSpecies> MakeSpecies() const;

	/** Die Liste bestimmt, was wächst. Eine Art, die hier fehlt, kommt in keiner Karte vor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation", meta = (SLRequired))
	TArray<TObjectPtr<USLVegetationDef>> Species;

	/** Baumscheibe unter Straßenbäumen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation", meta = (SLRequired))
	TSoftObjectPtr<UStaticMesh> PitMesh;

	/** Klima einer Karte ohne eigene Klimakarte. Bestimmt, welche Arten dort wachsen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place")
	ESLPlantClimate Climate = ESLPlantClimate::Coast;

	/** Anteil der bewachsenen Fläche mit Wald, der Rest ist Wiese. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "0", ClampMax = "1"))
	float ForestShare01 = 0.35f;

	/** Mittlerer Abstand zweier Waldstücke. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "20", ClampMax = "5000", Units = "m"))
	float ForestPatchM = 260.0f;

	/** Mittlerer Abstand zweier feuchter Senken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "20", ClampMax = "5000", Units = "m"))
	float MoisturePatchM = 150.0f;

	/** Größe der Flecken, in denen eine Art überwiegt. Klein = bunt gemischt, groß = ganze Wiesen aus einer Art. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "5", ClampMax = "1000", Units = "m"))
	float MixPatchM = 35.0f;

	/** Obergrenze für alle Bäume zusammen. Wollen die Arten eines Klimas mehr, teilen sie sich den Platz nach ihren Anteilen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "10", ClampMax = "3000"))
	float MaxTreesPerHaCount = 600.0f;

	/** Bäume und Büsche: Abstand zum Ende von Gehweg oder Standstreifen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "0", ClampMax = "50", Units = "m"))
	float WoodyRoadGapM = 1.0f;

	/** Gras und Bodendecker: Abstand zum Ende von Gehweg oder Standstreifen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "0", ClampMax = "10", Units = "m"))
	float GroundRoadGapM = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "0", ClampMax = "50", Units = "m"))
	float WoodyBuildingGapM = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "0", ClampMax = "10", Units = "m"))
	float GroundBuildingGapM = 0.3f;

	/** Abstand zweier Straßenbäume. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Street", meta = (ClampMin = "4", ClampMax = "100", Units = "m"))
	float StreetSpacingM = 12.0f;

	/** Freie Sicht an Kreuzungen: Abstand des ersten Baums zur Ecke. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Street", meta = (ClampMin = "0", ClampMax = "50", Units = "m"))
	float StreetCornerGapM = 10.0f;

	/** Breite des Pflanzstreifens am Bordstein. Der Rest des Gehwegs bleibt frei. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Street", meta = (ClampMin = "40", ClampMax = "200", Units = "cm"))
	float PlantingStripCm = 100.0f;

	/** Ab diesem Stamm hält ein Baum Autos auf. Dünnere Bäume bremsen wie Büsche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "5", ClampMax = "200", Units = "cm"))
	float StopTrunkCm = 30.0f;

	/** Um diesen Anteil wird ein Auto je Busch langsamer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "0", ClampMax = "1"))
	float BushSlow01 = 0.15f;

	/** Um diesen Anteil wird eine Figur am Rand eines Buschs langsamer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "0", ClampMax = "1"))
	float BushEdgeSlow01 = 0.2f;

	/** Dasselbe in der Mitte. Wer dort durch will, kommt kaum voran. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "0", ClampMax = "1"))
	float BushCoreSlow01 = 0.85f;

	/** So weit drückt eine Figur oder ein Reifen das Gras nieder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grass", meta = (ClampMin = "0.1", ClampMax = "3", Units = "m"))
	float PressRadiusM = 0.6f;

	/** Zeit, bis sich niedergedrücktes Gras aufgerichtet hat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grass", meta = (ClampMin = "0.5", ClampMax = "60", Units = "s"))
	float RecoverSec = 4.0f;

	/** Kantenlänge des Quadrats um die Kamera, in dem Gras Spuren zeigt. Muss zum Material passen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grass", meta = (ClampMin = "10", ClampMax = "200", Units = "m"))
	float TrackSizeM = 40.0f;

	/** Spuren im Gras für das Material. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grass", meta = (SLRequired))
	TObjectPtr<UTextureRenderTarget2D> TrackTexture;

	/** MPC_World: Mitte der Spuren und ihre Uhr. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grass", meta = (SLRequired))
	TObjectPtr<UMaterialParameterCollection> WorldParams;

	/** Name des Werts in WorldParams. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grass", meta = (SLRequired))
	FName TrackParameter = TEXT("GrassTracks");

	/** Körper, denen Zweige ausweichen. Im Material steht dahinter die Nummer, Push0 bis Push5. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grass", meta = (SLRequired))
	FName PushParameter = TEXT("Push");

	/** Stamm, gegen den gerade jemand gestoßen ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grass", meta = (SLRequired))
	FName ShakeParameter = TEXT("Shake");
};
