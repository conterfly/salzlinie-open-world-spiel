#include "Debug/SLBugReport.h"

#include "Debug/SLZipWriter.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformOutputDevices.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Interfaces/SLWallet.h"
#include "Interfaces/SLWanted.h"
#include "Interfaces/SLWeather.h"
#include "Interfaces/SLWorldClock.h"
#include "Misc/App.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "RHIGlobals.h"
#include "RenderTimer.h"
#include "Save/SLSaveFile.h"
#include "Save/SLSaveSubsystem.h"
#include "SLEventBus.h"
#include "SLLog.h"
#include "SLServices.h"
#include "Templates/SharedPointer.h"
#include "UnrealClient.h"

namespace
{
	TArray<uint8> ReadLogEnd(const FString& LogFile)
	{
		TArray<uint8> Bytes;
		// Das Spiel schreibt weiter in die Datei.
		const TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*LogFile, FILEREAD_AllowWrite | FILEREAD_Silent));
		if (Reader.IsValid())
		{
			const int64 Size = Reader->TotalSize();
			const int64 Count = FMath::Min(Size, FSLBugReport::MaxLogBytes);
			Reader->Seek(Size - Count);
			Bytes.SetNumUninitialized(static_cast<int32>(Count));
			Reader->Serialize(Bytes.GetData(), Count);
		}
		return Bytes;
	}
}

FSLBugReport::FSLBugReport()
	: Folder(FPaths::ProjectSavedDir() / TEXT("SL/Reports"))
{
}

FSLBugReport::~FSLBugReport()
{
	StopListening();
	if (WriteTask.IsValid())
	{
		WriteTask.Wait();
	}
}

void FSLBugReport::StopListening()
{
	if (ImageHandle.IsValid())
	{
		UGameViewportClient::OnScreenshotCaptured().Remove(ImageHandle);
		ImageHandle.Reset();
	}
}

bool FSLBugReport::Start(UGameInstance& Game, FInput&& Input)
{
	if (IsBusy())
	{
		UE_LOG(LogSLCore, Warning, TEXT("Es entsteht noch ein Fehlerbericht"));
		return false;
	}
	StartSec = FPlatformTime::Seconds();
	File.Reset();

	// Alles aus dem Spiel sofort holen. Danach kann es weiterlaufen, ohne den Bericht zu verfälschen.
	Content.Time = FDateTime::Now();
	Content.Text = MakeText(Game, Input);
	Content.Inputs = MoveTemp(Input.Inputs);
	if (USLSaveSubsystem* const Saves = Game.GetSubsystem<USLSaveSubsystem>())
	{
		Content.Save = FSLSaveFile::Encode(Saves->Capture());
	}
	if (USLEventBus* const Bus = Game.GetSubsystem<USLEventBus>())
	{
		Content.Events = FString::Join(Bus->GetLog().MakeCsvLines(), LINE_TERMINATOR);
	}
	Content.LogFile = FPlatformOutputDevices::GetAbsoluteLogFilename();
	Content.ZipFile = FPaths::ConvertRelativePathToFull(Folder / TEXT("Bericht_") + Content.Time.ToString(TEXT("%Y-%m-%d_%H-%M-%S")) + TEXT(".zip"));
	GLog->Flush();

	Stage = EStage::WaitForImage;
	if (Content.Pixels.IsEmpty() && Game.GetGameViewportClient() != nullptr)
	{
		ImageHandle = UGameViewportClient::OnScreenshotCaptured().AddRaw(this, &FSLBugReport::SetImage);
		// Mit Oberfläche, denn auch sie kann Fehler haben. Das Debug-Menü ist vorher zu.
		FScreenshotRequest::RequestScreenshot(/*bInShowUI*/ true, /*bInRestrictToGameViewport*/ true);
	}
	return true;
}

void FSLBugReport::SetImage(int32 Width, int32 Height, const TArray<FColor>& NewPixels)
{
	StopListening();
	if (Stage != EStage::Write && Width > 0 && Height > 0 && NewPixels.Num() == Width * Height)
	{
		Content.Pixels = NewPixels;
		Content.Size = FIntPoint(Width, Height);
	}
}

bool FSLBugReport::Update(double NowSec)
{
	if (Stage == EStage::WaitForImage)
	{
		const bool bWaiting = Content.Pixels.IsEmpty() && ImageHandle.IsValid() && NowSec - StartSec < ImageTimeoutSec;
		if (!bWaiting)
		{
			StopListening();
			Stage = EStage::Write;
			File = Content.ZipFile;
			WriteTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [Kept = MakeShared<FContent>(MoveTemp(Content))]() { return WriteZip(*Kept); });
			Content = FContent();
		}
		return false;
	}
	if (Stage != EStage::Write || !WriteTask.IsCompleted())
	{
		return false;
	}

	const bool bWritten = WriteTask.GetResult();
	WriteTask = {};
	Stage = EStage::Idle;
	DurationSec = FPlatformTime::Seconds() - StartSec;
	if (bWritten)
	{
		UE_LOG(LogSLCore, Display, TEXT("Fehlerbericht nach %.1f s: %s"), DurationSec, *File);
	}
	else
	{
		UE_LOG(LogSLCore, Error, TEXT("Fehlerbericht nicht geschrieben. Ist die Festplatte voll? %s"), *File);
		File.Reset();
	}
	return true;
}

bool FSLBugReport::WriteZip(FContent& Source)
{
	FSLZipWriter Zip(Source.Time);
	Zip.AddText(TEXT("Bericht.txt"), Source.Text);
	if (!Source.Pixels.IsEmpty())
	{
		for (FColor& Pixel : Source.Pixels)
		{
			// Das Bild vom Fenster hat keine sinnvolle Deckkraft.
			Pixel.A = 255;
		}
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(Source.Size.X, Source.Size.Y, TArrayView64<const FColor>(Source.Pixels.GetData(), Source.Pixels.Num()), Png);
		Zip.Add(TEXT("Bild.png"), TConstArrayView<uint8>(Png.GetData(), static_cast<int32>(Png.Num())));
	}
	Zip.Add(TEXT("Log.txt"), ReadLogEnd(Source.LogFile));
	Zip.Add(TEXT("Spielstand.sav"), Source.Save);
	Zip.AddText(TEXT("Ereignisse.csv"), Source.Events);
	if (!Source.Inputs.IsEmpty())
	{
		Zip.Add(TEXT("Eingaben.slinput"), Source.Inputs);
	}
	// SaveArrayToFile legt fehlende Ordner an.
	return FFileHelper::SaveArrayToFile(Zip.Finish(), *Source.ZipFile);
}

FString FSLBugReport::MakeText(UGameInstance& Game, const FInput& Input)
{
	TArray<FString> Lines;
	Lines.Add(TEXT("SALZLINIE Fehlerbericht"));
	Lines.Add(TEXT(""));
	Lines.Add(TEXT("Beschreibung: ") + (Input.Description.IsEmpty() ? FString(TEXT("keine")) : Input.Description));
	Lines.Add(TEXT(""));

	const UWorld* const World = Game.GetWorld();
	const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	Lines.Add(TEXT("Karte: ") + (World != nullptr ? UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) : FString(TEXT("keine"))));
	if (Player != nullptr && Player->GetPawn() != nullptr)
	{
		const FVector Location = Player->GetPawn()->GetActorLocation();
		const FRotator View = Player->GetControlRotation();
		const AActor* const Vehicle = Player->GetPawn()->GetAttachParentActor();
		Lines.Add(FString::Printf(TEXT("Ort: X %.0f Y %.0f Z %.0f cm, Blick %.0f Grad"), Location.X, Location.Y, Location.Z, View.Yaw));
		Lines.Add(FString::Printf(TEXT("Dorthin springen: sl.Teleport.At %.0f %.0f %.0f %.0f"), Location.X, Location.Y, Location.Z, View.Yaw));
		Lines.Add(TEXT("Figur: ") + Player->GetPawn()->GetName() + (Vehicle != nullptr ? TEXT(" im Auto ") + Vehicle->GetName() : FString()));
	}

	const ISLWorldClock& Clock = *USLServices::Find<ISLWorldClock>(&Game);
	const FSLWeatherState Weather = USLServices::Find<ISLWeather>(&Game)->GetWeather();
	Lines.Add(FString::Printf(TEXT("Spieltag %d, %.2f Uhr, Wetter %s, Fahndung %d, Geld %.2f Credits"), Clock.GetGameDay(), Clock.GetGameHour(),
		*StaticEnum<ESLWeather>()->GetNameStringByValue(static_cast<int64>(Weather.Current)), USLServices::Find<ISLWanted>(&Game)->GetLevel(),
		USLServices::Find<ISLWallet>(&Game)->GetBalanceCents() / 100.0));
	Lines.Add(TEXT(""));
	Lines.Add(FString::Printf(TEXT("Bildzeit %.1f ms, Game Thread %.1f ms, Render Thread %.1f ms, RAM %.0f MB"), FApp::GetDeltaTime() * 1000.0,
		FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformMemory::GetStats().UsedPhysical / 1048576.0));
	Lines.Add(TEXT("Rechner: ") + FPlatformMisc::GetCPUBrand().TrimStartAndEnd() + TEXT(", ") + GRHIAdapterName);
	Lines.Add(FString::Printf(TEXT("Build: %s, %s, Engine %s"), LexToString(FApp::GetBuildConfiguration()), FApp::GetBuildVersion(), *FEngineVersion::Current().ToString()));
	Lines.Add(TEXT(""));
	Lines.Add(TEXT("Letzte Befehle: ") + (Input.RecentCommands.IsEmpty() ? FString(TEXT("keine")) : FString::Join(Input.RecentCommands, TEXT(" | "))));
	Lines.Add(TEXT(""));
	Lines.Add(TEXT("Nachstellen:"));
	Lines.Add(TEXT("  Spielstand.sav als SL_Slot01.sav nach Saved/SaveGames kopieren, dann sl.Load.Slot 1"));
	Lines.Add(TEXT("  Eingaben.slinput nach Saved/SL/Inputs kopieren, dann sl.Input.Load Eingaben. Das spielt die letzten 60 s ab"));
	return FString::Join(Lines, LINE_TERMINATOR);
}
