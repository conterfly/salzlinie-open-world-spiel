#include "SLPreviewShoot.h"

#if WITH_SL_DEBUG

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Graphics/SLGraphicsSettings.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "SLLog.h"
#include "UnrealClient.h"

namespace
{
	/** Danach haben sich Texturen, Lumen und Schatten auf die neue Stufe eingestellt. */
	constexpr float SettleSec = 3.0f;
}

FSLPreviewShoot::~FSLPreviewShoot()
{
	FTSTicker::RemoveTicker(TickHandle);
}

FString FSLPreviewShoot::GetFileName(FName Option)
{
	return FPaths::ProjectDir() / TEXT("SourceData/030_Grafikeinstellungen/Vorschau") / Option.ToString() + TEXT(".png");
}

bool FSLPreviewShoot::Begin(UWorld& InWorld)
{
	USLGraphicsSettings* const Settings = USLGraphicsSettings::Get();
	if (TickHandle.IsValid() || Settings == nullptr || Settings->GetCatalog().Options.IsEmpty() || InWorld.GetGameViewport() == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("Keine Vorschaubilder: Es laeuft schon eine Aufnahme, oder Spielfenster und DA_QualityPresets fehlen"));
		return false;
	}
	World = &InWorld;
	OldChoices = Settings->GetChoices();
	OptionIndex = 0;
	SavedCount = 0;
	ShowStep(/*bBest*/ false);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FSLPreviewShoot::Tick));
	const int32 OptionCount = Settings->GetCatalog().Options.Num();
	UE_LOG(LogSLRender, Display, TEXT("%d Vorschaubilder, etwa %.0f s. Kamera so lange nicht bewegen"), OptionCount, OptionCount * SettleSec * 2.0f);
	return true;
}

void FSLPreviewShoot::ShowStep(bool bBest)
{
	bShowsBest = bBest;
	WaitSec = SettleSec;
	USLGraphicsSettings* const Settings = USLGraphicsSettings::Get();
	const FSLGraphicsOption& Option = Settings->GetCatalog().Options[OptionIndex];
	const TArray<const FSLGraphicsStep*> Steps = Settings->GetCatalog().GetSteps(Option.Id);
	USLQualityPresets::FChoices Shown = OldChoices;
	const bool bChangesPicture = Option.Kind == ESLGraphicsKind::Variables || Option.Kind == ESLGraphicsKind::RenderScale;
	if (bChangesPicture && !Steps.IsEmpty())
	{
		Shown.Add(Option.Id, bBest ? Steps.Last()->Step : Steps[0]->Step);
	}
	Settings->TryChoices(Shown);
}

bool FSLPreviewShoot::Tick(float DeltaTime)
{
	USLGraphicsSettings* const Settings = USLGraphicsSettings::Get();
	if (!World.IsValid() || Settings == nullptr)
	{
		TickHandle.Reset();
		return false;
	}
	WaitSec -= DeltaTime;
	if (WaitSec > 0.0f)
	{
		return true;
	}
	TArray<FColor> Pixels;
	if (!Capture(Pixels))
	{
		UE_LOG(LogSLRender, Error, TEXT("Das Spielfenster laesst sich nicht auslesen"));
		End();
		return false;
	}
	if (!bShowsBest)
	{
		LowPixels = MoveTemp(Pixels);
		ShowStep(/*bBest*/ true);
		return true;
	}

	const FString FileName = GetFileName(Settings->GetCatalog().Options[OptionIndex].Id);
	const TArray<FColor> Joined = Join(LowPixels, Pixels);
	// [PRÜFEN] FImageUtils::SaveImageByExtension in 5.9
	const bool bSaved = FImageUtils::SaveImageByExtension(*FileName, FImageView(Joined.GetData(), Width, Height));
	UE_CLOG(!bSaved, LogSLRender, Error, TEXT("%s laesst sich nicht schreiben"), *FileName);
	SavedCount += bSaved ? 1 : 0;
	++OptionIndex;
	if (!Settings->GetCatalog().Options.IsValidIndex(OptionIndex))
	{
		End();
		return false;
	}
	ShowStep(/*bBest*/ false);
	return true;
}

void FSLPreviewShoot::End()
{
	TickHandle.Reset();
	LowPixels.Empty();
	USLGraphicsSettings::Get()->TryChoices(OldChoices);
	UE_LOG(LogSLRender, Display, TEXT("%d Vorschaubilder gespeichert. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"), SavedCount);
}

bool FSLPreviewShoot::Capture(TArray<FColor>& OutPixels) const
{
	const UGameViewportClient* const Client = World->GetGameViewport();
	FViewport* const Viewport = Client != nullptr ? Client->Viewport : nullptr;
	TArray<FColor> Pixels;
	if (Viewport == nullptr || !Viewport->ReadPixels(Pixels) || Pixels.IsEmpty())
	{
		return false;
	}
	OutPixels = Shrink(Pixels, Viewport->GetSizeXY());
	return !OutPixels.IsEmpty();
}

TArray<FColor> FSLPreviewShoot::Shrink(const TArray<FColor>& Pixels, FIntPoint Size)
{
	TArray<FColor> Small;
	if (Size.X <= 0 || Size.Y <= 0 || Pixels.Num() != Size.X * Size.Y)
	{
		return Small;
	}
	// Größter Ausschnitt in 16 zu 9 aus der Mitte.
	const int32 CropWidth = FMath::Min(Size.X, Size.Y * Width / Height);
	const int32 CropHeight = FMath::Min(Size.Y, Size.X * Height / Width);
	const FIntPoint Start((Size.X - CropWidth) / 2, (Size.Y - CropHeight) / 2);
	Small.Reserve(Width * Height);
	for (int32 Row = 0; Row < Height; ++Row)
	{
		const int32 FirstRow = Start.Y + Row * CropHeight / Height;
		const int32 LastRow = FMath::Max(FirstRow, Start.Y + (Row + 1) * CropHeight / Height - 1);
		for (int32 Column = 0; Column < Width; ++Column)
		{
			const int32 FirstColumn = Start.X + Column * CropWidth / Width;
			const int32 LastColumn = FMath::Max(FirstColumn, Start.X + (Column + 1) * CropWidth / Width - 1);
			FLinearColor Sum(0.0f, 0.0f, 0.0f, 0.0f);
			for (int32 Y = FirstRow; Y <= LastRow; ++Y)
			{
				for (int32 X = FirstColumn; X <= LastColumn; ++X)
				{
					Sum += FLinearColor(Pixels[Y * Size.X + X]);
				}
			}
			FLinearColor Mean = Sum / static_cast<float>((LastRow - FirstRow + 1) * (LastColumn - FirstColumn + 1));
			Mean.A = 1.0f;
			Small.Add(Mean.ToFColor(/*bSRGB*/ true));
		}
	}
	return Small;
}

TArray<FColor> FSLPreviewShoot::Join(const TArray<FColor>& Low, const TArray<FColor>& High)
{
	constexpr int32 LineHalfWidth = 1;
	TArray<FColor> Joined = High;
	if (Low.Num() != Width * Height || High.Num() != Low.Num())
	{
		return Joined;
	}
	for (int32 Index = 0; Index < Joined.Num(); ++Index)
	{
		const int32 Offset = Index % Width - Width / 2;
		if (Offset >= -LineHalfWidth && Offset < LineHalfWidth)
		{
			Joined[Index] = FColor::White;
		}
		else if (Offset < 0)
		{
			Joined[Index] = Low[Index];
		}
	}
	return Joined;
}

#endif
