// Leistungsgrenzen aus Master 5 für die Anzeige im Spiel (007) und die Prüfung der Messläufe (008).
// Asset: /Game/SL/Core/008_Automatische-Tests/DA_PerfBudgets. Fehlt es, gelten die Werte aus dem Code, sie sind dieselben.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Perf/SLPerfCategory.h"

#include "SLPerfBudgets.generated.h"

UCLASS(BlueprintType)
class SLCORE_API USLPerfBudgets : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Asset oder, wenn es fehlt, die Standardwerte der Klasse. Nie nullptr. */
	static const USLPerfBudgets* Load();

	float GetCpuMs(ESLPerfCategory Category) const;

	/** Name für Anzeigen, z. B. „UI und Audio“. */
	static FString GetCategoryName(ESLPerfCategory Category);

	/** Mittlere Bildzeit. GPU und CPU müssen sie jede für sich einhalten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "1", ClampMax = "100", Units = "ms"))
	float FrameMs = 16.6f;

	/** 99 von 100 Bildern bleiben darunter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "1", ClampMax = "200", Units = "ms"))
	float Percentile99Ms = 20.0f;

	/** Erlaubte Überschreitung einer Kategorie, bevor ein Messlauf als nicht bestanden gilt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget", meta = (ClampMin = "0", ClampMax = "100", Units = "Percent"))
	float TolerancePct = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|CPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float AiMs = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|CPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float PhysicsMs = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|CPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float AnimationMs = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|CPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float GameplayMs = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|CPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float StreamingMs = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|CPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float UiAudioMs = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|GPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float GeometryMs = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|GPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float LumenMs = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|GPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float ShadowMs = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|GPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float MaterialMs = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|GPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float VolumetricMs = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|GPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float HairMs = 1.0f;

	/** Nachbearbeitung und TSR. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|GPU", meta = (ClampMin = "0", ClampMax = "50", Units = "ms"))
	float PostMs = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|Memory", meta = (ClampMin = "1024", ClampMax = "65536", Units = "MB"))
	int32 VideoMemoryMB = 10240;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Budget|Memory", meta = (ClampMin = "1024", ClampMax = "131072", Units = "MB"))
	int32 MemoryMB = 16384;
};
