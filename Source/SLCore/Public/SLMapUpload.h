// Schickt die geänderten Teile einer wandernden Karte in ihr Render Target.

#pragma once

#include "CoreMinimal.h"
#include "SLWanderMap.h"

class UTextureRenderTarget2D;

struct SLCORE_API FSLMapUpload
{
	/** Changes kommt aus TakeChanges. Ohne Grafikkarte oder Textur passiert nichts. */
	template <typename PixelType>
	static void Send(UTextureRenderTarget2D* Texture, const TSLWanderMap<PixelType>& Map, TConstArrayView<FIntRect> Changes)
	{
		SendBytes(Texture, reinterpret_cast<const uint8*>(Map.GetPixels().GetData()), Map.GetPixelCount(), sizeof(PixelType), Changes);
	}

private:
	static void SendBytes(UTextureRenderTarget2D* Texture, const uint8* Pixels, int32 PixelCount, int32 BytesPerPixel, TConstArrayView<FIntRect> Changes);
};
