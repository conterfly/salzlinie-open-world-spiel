#include "SLStreamingDrive.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Camera/CameraActor.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "RHIStats.h"
#include "SLProfileCsv.h"
#include "SLStreamingSubsystem.h"
#include "SLTestConditions.h"
#include "SLTrackMapTool.h"

namespace
{
	constexpr double BytesPerMB = 1024.0 * 1024.0;

	/** In diesem Umkreis darf keine Zelle fehlen (Modul 010). */
	constexpr double CheckRadiusCm = 40000.0;

	/** So viel länger als das Mittel macht ein Bild zum Stopp (Modul 010). */
	constexpr double StopMs = 5.0;

	/** Anteil des neuen Bildes am gleitenden Mittel, das sind etwa die letzten 50 Bilder. */
	constexpr double MeanShare01 = 0.02;

	/** So lange muss nach dem Laden Ruhe sein, damit Texturen und Speicher auf dem Endstand sind. */
	constexpr double DriveSettleSec = 5.0;

	constexpr double OpenTimeoutSec = 300.0;

	/** Der allererste Start übersetzt alle Shader der Karte. */
	constexpr double LoadTimeoutSec = 1800.0;
	constexpr double DriveFileTimeoutSec = 60.0;

	/** Hier gibt es in L_Test_010 nichts zu laden. */
	const FVector EmptyLocation(0.0, 5000000.0, 0.0);

	/** Was die Engine auf dem Game Thread für das Nachladen misst. [PRÜFEN: Namen in 5.9] */
	const TCHAR* const StreamingColumns[] =
	{
		TEXT("Exclusive/GameThread/AddToWorld"), TEXT("Exclusive/GameThread/RemoveFromWorld"), TEXT("Exclusive/GameThread/UpdateStreamingState"),
		TEXT("Exclusive/GameThread/UpdateLevelStreaming"), TEXT("Exclusive/GameThread/AsyncLoading")
	};

	double GetVideoMB()
	{
		FRHIMemoryStats Stats;
		RHIGetMemoryStats(Stats);
		return static_cast<double>(Stats.UsedLocal) / BytesPerMB;
	}
}

FSLStreamingDrive::FSLStreamingDrive(FAutomationTestBase& InTest, FPlan InPlan)
	: Test(InTest)
	, Plan(MoveTemp(InPlan))
{
}

UWorld* FSLStreamingDrive::FindGameWorld()
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game && Context.World() != nullptr)
		{
			return Context.World();
		}
	}
	return nullptr;
}

double FSLStreamingDrive::GetProcessMB()
{
	return static_cast<double>(FPlatformMemory::GetStats().UsedPhysical) / BytesPerMB;
}

bool FSLStreamingDrive::Update()
{
	const double Now = FPlatformTime::Seconds();
	if (Phase != EPhase::OpenMap && (!World.IsValid() || !Streaming.IsValid() || !Camera.IsValid()))
	{
		Test.AddError(TEXT("Die Karte wurde waehrend der Fahrt gewechselt"));
		return true;
	}
	switch (Phase)
	{
	case EPhase::OpenMap:
		if (!bOpened)
		{
			bOpened = true;
			PhaseStart = Now;
			return !OpenMap();
		}
		if (const UWorld* const Open = FindGameWorld(); Open != nullptr && Open->HasBegunPlay() && Open->GetOutermost()->GetName() == FSLTrackMapTool::MapPackageName)
		{
			if (!Begin())
			{
				return true;
			}
			SetPhase(Plan.bMeasureEmpty ? EPhase::Empty : EPhase::Load, Now);
		}
		else if (Now - PhaseStart > OpenTimeoutSec)
		{
			Test.AddError(TEXT("L_Test_010 oeffnet sich nicht"));
			return true;
		}
		break;

	case EPhase::Empty:
		MoveCamera(EmptyLocation);
		if (IsSettled(Now))
		{
			Result.EmptyMB = GetProcessMB();
			EmptyVideoMB = GetVideoMB();
			SetPhase(EPhase::Load, Now);
		}
		break;

	case EPhase::Load:
		MoveCamera(Plan.GetLocation(0.0));
		if (IsSettled(Now))
		{
			Result.StartMB = GetProcessMB();
			Result.MaxMB = Result.StartMB;
			FCsvProfiler::Get()->BeginCapture();
			SetPhase(EPhase::Drive, Now);
		}
		break;

	case EPhase::Drive:
		MoveCamera(Plan.GetLocation(FMath::Min(Now - PhaseStart, Plan.DurationSec)));
		Sample(Now);
		if (Plan.OnFrame)
		{
			Plan.OnFrame(*World);
		}
		if (Now - PhaseStart >= Plan.DurationSec)
		{
			File = FCsvProfiler::Get()->EndCapture();
			GEngine->ForceGarbageCollection(/*bFullPurge*/ true);
			SetPhase(EPhase::Return, Now);
		}
		break;

	case EPhase::Return:
		if (IsSettled(Now))
		{
			Result.EndMB = GetProcessMB();
			SetPhase(EPhase::ReadFile, Now);
		}
		break;

	case EPhase::ReadFile:
		if (File.IsReady())
		{
			return Finish();
		}
		if (Now - PhaseStart > DriveFileTimeoutSec)
		{
			Test.AddError(TEXT("Der CSV Profiler schreibt seine Datei nicht"));
			return true;
		}
		break;
	}
	if (Phase != EPhase::Drive && Now - PhaseStart > LoadTimeoutSec)
	{
		Test.AddError(TEXT("Die Zellen werden nicht fertig"));
		return true;
	}
	return false;
}

bool FSLStreamingDrive::OpenMap()
{
	const UWorld* const Open = FindGameWorld();
	if (Open == nullptr)
	{
		Test.AddError(TEXT("Kein laufendes Spiel. Mit Tools/Test.ps1 -Game starten"));
		return false;
	}
	if (!FPackageName::DoesPackageExist(FSLTrackMapTool::MapPackageName))
	{
		Test.AddError(TEXT("L_Test_010 fehlt. Editor schliessen und Tools/CreateMap.ps1 ausfuehren"));
		return false;
	}
	if (Open->GetOutermost()->GetName() != FSLTrackMapTool::MapPackageName)
	{
		UGameplayStatics::OpenLevel(Open, FSLTrackMapTool::MapPackageName);
	}
	return true;
}

bool FSLStreamingDrive::Begin()
{
	World = FindGameWorld();
	Streaming = World->GetSubsystem<USLStreamingSubsystem>();
	APlayerController* const Player = World->GetFirstPlayerController();
	Camera = World->SpawnActor<ACameraActor>();
	if (!Streaming.IsValid() || !Streaming->IsStreaming() || Player == nullptr || !Camera.IsValid())
	{
		Test.AddError(TEXT("L_Test_010 laedt nicht nach. Karte loeschen und mit Tools/CreateMap.ps1 neu anlegen"));
		return false;
	}
	Player->SetViewTarget(Camera.Get());
	// Die Figur bleibt, wo sie ist, und fällt während der Messung nicht ins Leere.
	Player->SetIgnoreMoveInput(true);
	for (const TCHAR* const Command : { TEXT("t.MaxFPS 0"), TEXT("r.VSync 0"), TEXT("r.ScreenPercentage 66.7") })
	{
		GEngine->Exec(World.Get(), Command);
	}
	return true;
}

void FSLStreamingDrive::SetPhase(EPhase NewPhase, double Now)
{
	Phase = NewPhase;
	PhaseStart = Now;
	LastFrameSec = 0.0;
}

void FSLStreamingDrive::MoveCamera(const FVector& Location) const
{
	const FVector Step = Location - Camera->GetActorLocation();
	const FRotator View = Step.SizeSquared2D() > 1.0 ? FRotator(0.0, Step.Rotation().Yaw, 0.0) : Camera->GetActorRotation();
	Camera->SetActorLocationAndRotation(Location, View);
}

bool FSLStreamingDrive::IsSettled(double Now) const
{
	return Now - PhaseStart >= DriveSettleSec && Streaming->CountCells(Camera->GetActorLocation(), CheckRadiusCm).GetMissing() == 0 && !FSLTestConditions::AreAssetsCompiling();
}

void FSLStreamingDrive::Sample(double Now)
{
	const double FrameMs = (Now - LastFrameSec) * 1000.0;
	const bool bFirstFrame = LastFrameSec == 0.0;
	LastFrameSec = Now;
	if (bFirstFrame)
	{
		MeanFrameMs = 0.0;
		return;
	}
	MeanFrameMs = MeanFrameMs > 0.0 ? MeanFrameMs : FrameMs;
	const double OverMs = FrameMs - MeanFrameMs;
	Result.StopCount += OverMs > StopMs ? 1 : 0;
	Result.LongestStopMs = FMath::Max(Result.LongestStopMs, OverMs);
	MeanFrameMs = FMath::Lerp(MeanFrameMs, FrameMs, MeanShare01);

	const int32 Missing = Streaming->CountCells(Camera->GetActorLocation(), CheckRadiusCm).GetMissing();
	++Result.FrameCount;
	Result.MissingFrameCount += Missing > 0 ? 1 : 0;
	Result.MaxMissingCells = FMath::Max(Result.MaxMissingCells, Missing);
	Result.MaxMB = FMath::Max(Result.MaxMB, GetProcessMB());
	Result.MaxVideoMB = FMath::Max(Result.MaxVideoMB, GetVideoMB() - EmptyVideoMB);
}

bool FSLStreamingDrive::Finish()
{
	const FString FileName = File.Get();
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *FileName))
	{
		Test.AddError(FString::Printf(TEXT("%s ist nicht lesbar"), *FileName));
		return true;
	}
	for (const TCHAR* const Column : StreamingColumns)
	{
		// Eine fehlende Spalte heißt, dass die Engine diese Arbeit nie auf dem Game Thread gemacht hat.
		double MeanMs = 0.0;
		Result.StreamingMs += FSLProfileCsv::ReadColumn(Lines, Column, MeanMs) ? MeanMs : 0.0;
	}
	Test.AddInfo(FString::Printf(TEXT("%d Bilder, fehlende Zellen in %d Bildern (hoechstens %d), %d Stopps, groesster Abstand zum Mittel %.1f ms, Nachladen %.2f ms, %s"),
		Result.FrameCount, Result.MissingFrameCount, Result.MaxMissingCells, Result.StopCount, Result.LongestStopMs, Result.StreamingMs, *FileName));
	Test.AddInfo(FString::Printf(TEXT("Speicher: Anfang %.0f MB, Ende %.0f MB, hoechstens %.0f MB, ohne Zellen %.0f MB, Grafikspeicher %.0f MB"),
		Result.StartMB, Result.EndMB, Result.MaxMB, Result.EmptyMB, Result.MaxVideoMB));
	Plan.OnFinished(Result);
	return true;
}

#endif
