#include "Save/SLSavePreview.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "RenderGraphUtils.h"
#include "RenderingThread.h"
#include "RHIGPUReadback.h"
#include "Save/SLSaveImage.h"
#include "SceneView.h"

TSharedPtr<FSLSavePreview> FSLSavePreview::Create(UWorld* World)
{
	if (World == nullptr || World->GetGameViewport() == nullptr || !FApp::CanEverRender())
	{
		return nullptr;
	}
	return FSceneViewExtensions::NewExtension<FSLSavePreview>(World);
}

FSLSavePreview::FSLSavePreview(const FAutoRegister& AutoRegister, UWorld* World)
	: FWorldSceneViewExtension(AutoRegister, World)
{
}

FSLSavePreview::~FSLSavePreview() = default;

void FSLSavePreview::PostRenderViewFamily_RenderThread(FRDGBuilder& GraphBuilder, FSceneViewFamily& ViewFamily)
{
	const bool bIsMainView = ViewFamily.Views.Num() > 0 && ViewFamily.Views[0] != nullptr && !ViewFamily.Views[0]->bIsSceneCapture && !ViewFamily.Views[0]->bIsReflectionCapture;
	FRHITexture* const Target = ViewFamily.RenderTarget != nullptr ? ViewFamily.RenderTarget->GetRenderTargetTexture().GetReference() : nullptr;
	if (Readback.IsValid() || bDone || !bIsMainView || Target == nullptr)
	{
		return;
	}
	SourceSize = Target->GetDesc().Extent;
	SourceFormat = Target->GetFormat();
	Readback = MakeUnique<FRHIGPUTextureReadback>(TEXT("SLSavePreview"));
	AddEnqueueCopyPass(GraphBuilder, Readback.Get(), RegisterExternalTexture(GraphBuilder, Target, TEXT("SLSavePreviewSource")));
}

bool FSLSavePreview::Poll()
{
	if (!bDone)
	{
		// Der Befehl hält das Objekt am Leben, auch wenn der Spielstand inzwischen ohne Bild weitergeht.
		ENQUEUE_RENDER_COMMAND(SLSavePreview)([Self = StaticCastSharedRef<FSLSavePreview>(AsShared())](FRHICommandListImmediate&)
		{
			Self->ReadBack_RenderThread();
		});
	}
	return bDone;
}

void FSLSavePreview::ReadBack_RenderThread()
{
	if (bDone || !Readback.IsValid() || !Readback->IsReady())
	{
		return;
	}
	int32 RowPitch = 0;
	if (const void* const Source = Readback->Lock(RowPitch))
	{
		Pixels = FSLSaveImage::Shrink(Source, SourceFormat, SourceSize, RowPitch);
		Readback->Unlock();
	}
	Readback.Reset();
	bDone = true;
}

TArray<FColor> FSLSavePreview::TakePixels()
{
	return bDone ? MoveTemp(Pixels) : TArray<FColor>();
}
