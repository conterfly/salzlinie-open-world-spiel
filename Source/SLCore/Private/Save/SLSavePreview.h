// Vorschaubild aus dem laufenden Bild, ohne dass Spiel oder Grafikkarte darauf warten.

#pragma once

#include "CoreMinimal.h"
#include "PixelFormat.h"
#include "SceneViewExtension.h"
#include "Templates/SharedPointer.h"
#include "Templates/UniquePtr.h"

#include <atomic>

class FRHIGPUTextureReadback;
class FSceneViewFamily;
class UWorld;

/**
 * Kopiert das nächste fertige Bild dieser Welt in einen lesbaren Puffer und verkleinert es, sobald die Grafikkarte fertig ist.
 * Das Bild entsteht vor der Oberfläche, Menüs sind also nicht darauf.
 */
class FSLSavePreview final : public FWorldSceneViewExtension
{
public:
	/** nullptr, wenn es kein Bild geben kann, z. B. auf einem Rechner ohne Grafik. */
	static TSharedPtr<FSLSavePreview> Create(UWorld* World);

	FSLSavePreview(const FAutoRegister& AutoRegister, UWorld* World);
	virtual ~FSLSavePreview() override;

	/** Einmal je Bild im Game Thread. true, wenn das Bild fertig oder nicht möglich ist. */
	bool Poll();

	/** Leer, solange nichts fertig ist. */
	TArray<FColor> TakePixels();

	virtual void PostRenderViewFamily_RenderThread(FRDGBuilder& GraphBuilder, FSceneViewFamily& ViewFamily) override;

private:
	void ReadBack_RenderThread();

	/** Alles bis bDone gehört dem Render Thread, danach dem Game Thread. */
	TUniquePtr<FRHIGPUTextureReadback> Readback;
	FIntPoint SourceSize = FIntPoint::ZeroValue;
	EPixelFormat SourceFormat = PF_Unknown;
	TArray<FColor> Pixels;
	std::atomic<bool> bDone = false;
};
