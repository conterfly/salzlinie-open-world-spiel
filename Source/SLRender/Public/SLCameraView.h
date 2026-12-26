// Was die Kamera gerade zeigt, nach Kollision und Übergang.

#pragma once

#include "CoreMinimal.h"

#include "SLCameraView.generated.h"

USTRUCT(BlueprintType)
struct SLRENDER_API FSLCameraView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "SL|Camera")
	FVector Location = FVector::ZeroVector;

	/** Ohne Erschütterung. */
	UPROPERTY(BlueprintReadOnly, Category = "SL|Camera")
	FRotator Rotation = FRotator::ZeroRotator;

	/** Waagerechtes Sichtfeld bei 16:9. */
	UPROPERTY(BlueprintReadOnly, Category = "SL|Camera")
	float FovDeg = 75.0f;

	/** Abstand zur verfolgten Figur, für Tiefenschärfe in den Modulen 071 und 087. */
	UPROPERTY(BlueprintReadOnly, Category = "SL|Camera")
	float FocusDistanceCm = 0.0f;
};
