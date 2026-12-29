// Zahlen, Bausteine und Modelle für die Partikel (Modul 028).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SLFxPart.h"

#include "SLFxSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;
class USLFxDef;
class USLSurfaceTable;

UCLASS(BlueprintType)
class SLRENDER_API USLFxSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxPartCount = 15;

	/** Bausteine aus SourceData/028_Partikel/SLFxPart.csv. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (SLRequired, TitleProperty = "Name"))
	TArray<FSLFxPart> Parts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (SLRequired))
	TArray<TObjectPtr<USLFxDef>> Effects;

	/** Vierecke in einem Mesh: SM_Fx_8, SM_Fx_32, SM_Fx_128, aufsteigend. Jedes Teilchen ist eins davon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (SLRequired))
	TArray<TObjectPtr<UStaticMesh>> Meshes;

	/** Ein Material je Eintrag von ESLFxLook, in derselben Reihenfolge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (SLRequired))
	TArray<TObjectPtr<UMaterialInterface>> Materials;

	/** Farben des Staubs je Untergrund. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (SLRequired))
	TObjectPtr<const USLSurfaceTable> Surfaces;

	/** Spritzer, wo der Regen auftrifft. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rain", meta = (SLRequired))
	TObjectPtr<UStaticMesh> SplashMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rain", meta = (SLRequired))
	TObjectPtr<UMaterialInterface> SplashMaterial;

	/** Ab dieser Regenmenge spritzt es überall gleich dicht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Rain", meta = (ClampMin = "0.1", ClampMax = "100"))
	float FullSplashMmH = 12.0f;

	/** Rechenzeit der Grafikkarte für alle Effekte zusammen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0.01", ClampMax = "5"))
	float BudgetMs = 0.4f;

	/** Ab diesem Anteil des Budgets entstehen weniger Teilchen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0.1", ClampMax = "1"))
	float SlowFrom01 = 0.9f;

	/** Um diesen Anteil sinkt die Menge dann je Schritt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0", ClampMax = "0.9"))
	float SlowStep01 = 0.25f;

	/** Zeit zwischen zwei Schritten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0.01", ClampMax = "2"))
	float SlowStepSec = 0.1f;

	/** Mehr vom Budget bekommt ein einzelner Effekt nicht. Steht man mitten in einer Explosion, hat sie weniger Teilchen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0.05", ClampMax = "1"))
	float OneEffect01 = 0.5f;

	/** Bei Überlast fallen zuerst die Effekte weg, die weiter entfernt sind als das. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "1", ClampMax = "500"))
	float DropFromM = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "100", ClampMax = "200000"))
	int32 MaxParticleCount = 40000;

	/** Kosten je Teilchen und je Million beleuchteter oder einfacher Bildpunkte. [PRÜFEN] mit SL.Render.028.GpuCost auf der echten Karte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0", ClampMax = "1"))
	float MillionParticlesMs = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0", ClampMax = "10"))
	float LitMegapixelMs = 0.09f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0", ClampMax = "10"))
	float PlainMegapixelMs = 0.04f;

	/** Lampen in Feuern und Explosionen, die gleichzeitig leuchten. Die nächsten gewinnen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0", ClampMax = "64"))
	int32 MaxLightCount = 12;

	/** Ab diesem Schlupf raucht ein Reifen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Tire", meta = (ClampMin = "0", ClampMax = "100"))
	float SmokeSlipPct = 25.0f;

	/** Reibt das Gummi so schnell, ist der Rauch am dichtesten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Tire", meta = (ClampMin = "0.1", ClampMax = "50"))
	float FullSmokeMps = 9.0f;

	/** Ab diesem Tempo zieht ein Reifen Staub oder Gischt hinter sich her. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Tire", meta = (ClampMin = "0", ClampMax = "200"))
	float DustFromKmh = 20.0f;

	/** Bei diesem Tempo ist die Fahne am dichtesten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Tire", meta = (ClampMin = "1", ClampMax = "300"))
	float FullDustKmh = 110.0f;

	/** Ab dieser Nässe spritzt es, statt zu stauben oder zu rauchen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Tire", meta = (ClampMin = "0", ClampMax = "100"))
	float WetFromPct = 50.0f;

	/** Ab dieser Feuchte klumpt der Boden, statt zu stauben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Tire", meta = (ClampMin = "0", ClampMax = "100"))
	float MudFromPct = 45.0f;

	/** Zeit zwischen zwei Wolken eines Rads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Tire", meta = (ClampMin = "0.01", ClampMax = "1"))
	float TireStepSec = 0.12f;

	/** Ab dieser Windstärke treiben Laub und Staub über den Boden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wind", meta = (ClampMin = "0", ClampMax = "50"))
	float GustFromMps = 6.0f;

	/** nullptr, wenn es den Baustein nicht gibt. */
	const FSLFxPart* FindPart(FName Name) const { return Parts.FindByPredicate([Name](const FSLFxPart& Part) { return Part.Name == Name; }); }
};
