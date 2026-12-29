#include "SLMapUpload.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Misc/App.h"
#include "RHICommandList.h"
#include "RenderingThread.h"
#include "TextureResource.h"

namespace
{
	/** Ein geändertes Rechteck mit seinen Bildpunkten. */
	struct FMapPart
	{
		FIntRect Rect;
		TArray<uint8> Bytes;
	};
}

void FSLMapUpload::SendBytes(UTextureRenderTarget2D* Texture, const uint8* Pixels, int32 PixelCount, int32 BytesPerPixel, TConstArrayView<FIntRect> Changes)
{
	FTextureRenderTargetResource* const Target = Texture != nullptr && FApp::CanEverRender() ? Texture->GameThread_GetRenderTargetResource() : nullptr;
	if (Target == nullptr || Changes.IsEmpty())
	{
		return;
	}
	if (!ensureMsgf(Texture->SizeX == PixelCount && Texture->SizeY == PixelCount, TEXT("%s hat %d x %d Bildpunkte statt %d"), *Texture->GetName(), Texture->SizeX, Texture->SizeY, PixelCount))
	{
		return;
	}
	TArray<FMapPart> Parts;
	Parts.Reserve(Changes.Num());
	for (const FIntRect& Rect : Changes)
	{
		FMapPart& Part = Parts.AddDefaulted_GetRef();
		Part.Rect = Rect;
		Part.Bytes.Reserve(Rect.Area() * BytesPerPixel);
		for (int32 Row = Rect.Min.Y; Row < Rect.Max.Y; ++Row)
		{
			Part.Bytes.Append(Pixels + (static_cast<int64>(Row) * PixelCount + Rect.Min.X) * BytesPerPixel, Rect.Width() * BytesPerPixel);
		}
	}
	// [PRÜFEN] UpdateTexture2D auf einem Render Target: in 5.8 erlaubt, der Übergang nach CopyDest gehört dazu.
	ENQUEUE_RENDER_COMMAND(SLMapUpload)([Target, BytesPerPixel, Uploads = MoveTemp(Parts)](FRHICommandListImmediate& RHICmdList)
	{
		FRHITexture* const Image = Target->GetRenderTargetTexture();
		if (Image == nullptr)
		{
			return;
		}
		RHICmdList.Transition(FRHITransitionInfo(Image, ERHIAccess::SRVMask, ERHIAccess::CopyDest));
		for (const FMapPart& Part : Uploads)
		{
			const FUpdateTextureRegion2D Region(Part.Rect.Min.X, Part.Rect.Min.Y, /*InSrcX*/ 0, /*InSrcY*/ 0, Part.Rect.Width(), Part.Rect.Height());
			RHICmdList.UpdateTexture2D(Image, /*MipIndex*/ 0, Region, Part.Rect.Width() * BytesPerPixel, Part.Bytes.GetData());
		}
		RHICmdList.Transition(FRHITransitionInfo(Image, ERHIAccess::CopyDest, ERHIAccess::SRVMask));
	});
}
