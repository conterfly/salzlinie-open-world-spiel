// Senken rund um die Kamera, zusammengesetzt aus den geladenen Kacheln. Dieselben Bytes liest das Material und die Haftung.

#pragma once

#include "CoreMinimal.h"
#include "SLWanderMap.h"
#include "UObject/ObjectPtr.h"
#include "UObject/WeakObjectPtrTemplates.h"

class USLPuddleMask;

/** 256 x 256 m mit 25 cm Auflösung. Weiter weg sieht man nur nasse Straße. */
class SLRENDER_API FSLPuddleMap
{
public:
	static constexpr int32 PixelCount = 1024;

	FSLPuddleMap();

	void MoveTo(const FVector2D& ViewLocation);

	void Add(const USLPuddleMask& Mask);
	void Remove(const USLPuddleMask& Mask);

	/** Tiefe der Senke, zwischen den Zellen weich. Außerhalb des Quadrats 0. */
	double GetHollowCm(const FVector2D& Place) const;

	TSLWanderMap<uint8>& GetMap() { return Map; }
	const TSLWanderMap<uint8>& GetMap() const { return Map; }

private:
	/** Kopiert, was die geladenen Kacheln über diese Zellen wissen. */
	void Copy(const FIntRect& Cells);

	TSLWanderMap<uint8> Map;
	TMap<FIntPoint, TWeakObjectPtr<const USLPuddleMask>> Tiles;
};
