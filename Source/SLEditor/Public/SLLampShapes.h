// Formen der Leuchten: Laterne mit LED oder Natriumdampf, Ladenlampe, Leuchtrahmen.

#pragma once

#include "CoreMinimal.h"
#include "SLMeshShape.h"

struct SLEDITOR_API FSLLampShapes
{
	/** Materialplätze. */
	static const FName MetalSlot;
	static const FName GlowSlot;

	/** Mast, Ausleger und Kopf wie in ASLStreetLamp: Fuß im Ursprung, +X zur Fahrbahn. */
	static FSLMeshShape MakeStreetLamp(bool bSodium);

	/** Leuchtende Fläche unter dem Kopf. */
	static FSLMeshShape MakeStreetGlass(bool bSodium);

	/** Bügel und Schirm, passend zu USLWindowLightComponent::GetShopLampPlace. Ursprung ist die Mitte des Ladenschilds. */
	static FSLMeshShape MakeShopLamp();

	/** Zwei Glasröhren rund um das Ladenschild samt Haltern. Der erste Platz ist das leuchtende Glas. */
	static FSLMeshShape MakeNeonFrame();
};
