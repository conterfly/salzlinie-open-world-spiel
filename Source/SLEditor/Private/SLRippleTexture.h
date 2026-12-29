// Zeichnet T_RainRipple: 16 Bilder von Tropfenringen auf Wasser, die nahtlos von vorn beginnen.

#pragma once

#include "CoreMinimal.h"
#include "ImageCore.h"

class UTexture2D;

struct FSLRippleTexture
{
	/** Bilder je Zeile und Spalte. So liest sie auch SLMaterialCode::Puddle. */
	static constexpr int32 FrameRowCount = 4;
	static constexpr int32 FrameSizePx = 128;

	/** Rot und Grün sind die Neigung der Wasserfläche, 0,5 heißt eben. */
	static FImage MakeImage();

	static void Write(UTexture2D& Texture);
};
