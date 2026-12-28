// Ein Ort zum Anspringen: Name, Karte, Platz und Blickrichtung.

#pragma once

#include "CoreMinimal.h"

#include "SLDebugPlace.generated.h"

USTRUCT(BlueprintType)
struct SLCORE_API FSLDebugPlace
{
	GENERATED_BODY()

	/** Ohne Leerzeichen, denn der Name steht im Befehl: sl.Teleport.To Kaffeehaus */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Debug", meta = (SLRequired))
	FName Name;

	/** Kurzer Name der Karte, z. B. L_M1. Leer heißt: in jeder Karte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Debug")
	FName Map;

	/** Die Höhe darf ungenau sein, die Figur landet auf dem Boden darunter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Debug")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Debug")
	FRotator View = FRotator::ZeroRotator;
};
