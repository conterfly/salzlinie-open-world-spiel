// Ein Effekt aus dem Katalog als Asset, z. B. DA_Fx_TireSmoke. Zahlen aus SourceData/028_Partikel/SLFxDef.csv

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "GameplayTagContainer.h"
#include "UObject/SoftObjectPtr.h"

#include "SLFxDef.generated.h"

class UNiagaraSystem;

/** Bei Überlast bleibt das Wichtigste stehen. */
UENUM(BlueprintType)
enum class ESLFxPriority : uint8
{
	/** Schmuck, z. B. fallende Blätter */
	Low,
	Normal,
	/** Gehört zum Geschehen, z. B. Einschläge und Reifenrauch */
	High,
	/** Muss man sehen, z. B. ein brennendes Auto */
	Vital
};

/**
 * Besteht aus höchstens vier Bausteinen aus DA_FxSettings. ParticleCount, SizeFactor, SpeedFactor und LifeFactor haben je Baustein einen Eintrag:
 * die Zahl der Teilchen und Faktoren auf Größe, Tempo und Lebenszeit.
 */
UCLASS(BlueprintType, meta = (SLIdDomain = "Fx"))
class SLRENDER_API USLFxDef : public USLDefinition
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxPartCount = 4;

	/** Damit wird er gespielt, siehe SLFxTags.h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (Categories = "SL.Fx", SLRequired))
	FGameplayTag Effect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx")
	ESLFxPriority Priority = ESLFxPriority::Normal;

	/** Weiter weg entsteht der Effekt gar nicht erst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "1", ClampMax = "2000"))
	float RangeM = 60.0f;

	/** So oft gibt es ihn höchstens gleichzeitig. Danach ersetzt ein neuer den ältesten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "1", ClampMax = "400"))
	int32 MaxCount = 40;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx")
	TArray<FName> Parts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "1", ClampMax = "128"))
	TArray<int32> ParticleCount;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0.01", ClampMax = "50"))
	TArray<float> SizeFactor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "50"))
	TArray<float> SpeedFactor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0.01", ClampMax = "50"))
	TArray<float> LifeFactor;

	/** Farbe statt der des Bausteins, je Baustein ein Eintrag. Weiß lässt sie, wie sie ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx")
	TArray<FLinearColor> Colors;

	/** So sehr färbt der Boden an der Stelle die Teilchen. 1 = roter Sand gibt roten Staub. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "1"))
	float GroundColor01 = 0.0f;

	/** Lichtstärke einer Lampe im Effekt, 0 = keine. Eine Kerze hat 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "1000000"))
	float LightCd = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "1", ClampMax = "200"))
	float LightRangeM = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "1000", ClampMax = "15000"))
	float LightKelvin = 1900.0f;

	/** Bei einmaligen Effekten: So schnell verlischt das Licht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0.01", ClampMax = "20"))
	float LightSec = 0.3f;

	/** Fertiges Niagara-System, z. B. von Fab. Ist es gesetzt, spielt es statt der Bausteine. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx")
	TSoftObjectPtr<UNiagaraSystem> System;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
