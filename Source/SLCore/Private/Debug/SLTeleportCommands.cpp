// Konsolenbefehle zum Umsetzen der Figur (im Auto springt das Auto mit):
//
//   sl.Teleport.To <Ort>            Ort aus DA_DebugTeleports
//   sl.Teleport.At <X> <Y> <Z> [Yaw]  freie Stelle in cm, Zeile steht in jedem Fehlerbericht
//   sl.Teleport.Next                nächster Ort der Liste
//   sl.Teleport.Here                eigener Standort ins Log, zum Eintragen in das Asset
//   sl.Teleport.List                alle Orte der Karte

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Debug/SLDebugSubsystem.h"
#include "Debug/SLDebugTeleports.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "SLLog.h"

namespace
{
	/** nullptr mit Hinweis im Log, wenn kein Spiel läuft. */
	USLDebugSubsystem* FindTeleportTools(const UWorld* World)
	{
		USLDebugSubsystem* const Tools = USLDebugSubsystem::Get(World);
		UE_CLOG(Tools == nullptr, LogSLCore, Error, TEXT("Springen geht nur im Spiel. Zuerst Play druecken"));
		return Tools;
	}

	TArray<FString> ReadPlaceNames(const UWorld* World)
	{
		TArray<FString> Names;
		if (const USLDebugSubsystem* const Tools = USLDebugSubsystem::Get(World))
		{
			for (const FSLDebugPlace& Place : Tools->GetTeleports().GetPlaces(Tools->GetMapName()))
			{
				Names.Add(Place.Name.ToString());
			}
		}
		return Names;
	}

	void TeleportToPlace(const TArray<FString>& Args, UWorld* World)
	{
		USLDebugSubsystem* const Tools = FindTeleportTools(World);
		if (Tools == nullptr)
		{
			return;
		}
		const FSLDebugPlace* const Place = Args.Num() == 1 ? Tools->GetTeleports().FindPlace(FName(*Args[0]), Tools->GetMapName()) : nullptr;
		if (Place == nullptr)
		{
			UE_LOG(LogSLCore, Error, TEXT("Kein solcher Ort. Auf der Karte %s gibt es: %s"), *Tools->GetMapName().ToString(), *FString::Join(ReadPlaceNames(World), TEXT(", ")));
			return;
		}
		Tools->TeleportTo(Place->Location, Place->View);
	}

	void TeleportAt(const TArray<FString>& Args, UWorld* World)
	{
		USLDebugSubsystem* const Tools = FindTeleportTools(World);
		if (Tools == nullptr)
		{
			return;
		}
		if (Args.Num() < 3 || Args.Num() > 4 || Args.ContainsByPredicate([](const FString& Arg) { return !Arg.IsNumeric(); }))
		{
			UE_LOG(LogSLCore, Error, TEXT("Drei oder vier Zahlen angeben: X, Y, Z in cm und die Blickrichtung in Grad"));
			return;
		}
		const FVector Location(FCString::Atod(*Args[0]), FCString::Atod(*Args[1]), FCString::Atod(*Args[2]));
		Tools->TeleportTo(Location, FRotator(0.0, Args.Num() == 4 ? FCString::Atod(*Args[3]) : 0.0, 0.0));
	}

	void TeleportNext(UWorld* World)
	{
		USLDebugSubsystem* const Tools = FindTeleportTools(World);
		const TArray<FSLDebugPlace> Places = Tools != nullptr ? Tools->GetTeleports().GetPlaces(Tools->GetMapName()) : TArray<FSLDebugPlace>();
		const AActor* const Mover = Tools != nullptr && World->GetFirstPlayerController() != nullptr ? FSLDebugTeleporter::FindMover(*World->GetFirstPlayerController()) : nullptr;
		if (Places.IsEmpty() || Mover == nullptr)
		{
			UE_CLOG(Tools != nullptr, LogSLCore, Error, TEXT("Keine Orte oder keine Figur auf dieser Karte"));
			return;
		}

		// Der nächstgelegene Ort ist der aktuelle, danach kommt der nächste in der Liste.
		int32 Nearest = 0;
		for (int32 Index = 1; Index < Places.Num(); ++Index)
		{
			const FVector Current = Mover->GetActorLocation();
			if (FVector::DistSquared(Places[Index].Location, Current) < FVector::DistSquared(Places[Nearest].Location, Current))
			{
				Nearest = Index;
			}
		}
		const FSLDebugPlace& Next = Places[(Nearest + 1) % Places.Num()];
		UE_LOG(LogSLCore, Display, TEXT("Naechster Ort: %s"), *Next.Name.ToString());
		Tools->TeleportTo(Next.Location, Next.View);
	}

	void PrintPlace(UWorld* World)
	{
		const APlayerController* const Player = FindTeleportTools(World) != nullptr ? World->GetFirstPlayerController() : nullptr;
		const AActor* const Mover = Player != nullptr ? FSLDebugTeleporter::FindMover(*Player) : nullptr;
		if (Mover == nullptr)
		{
			return;
		}
		const FVector Location = Mover->GetActorLocation();
		UE_LOG(LogSLCore, Display, TEXT("sl.Teleport.At %.0f %.0f %.0f %.0f"), Location.X, Location.Y, Location.Z, Player->GetControlRotation().Yaw);
	}

	void ListPlaces(UWorld* World)
	{
		if (const USLDebugSubsystem* const Tools = FindTeleportTools(World))
		{
			for (const FSLDebugPlace& Place : Tools->GetTeleports().GetPlaces(Tools->GetMapName()))
			{
				UE_LOG(LogSLCore, Display, TEXT("%s: %s"), *Place.Name.ToString(), *Place.Location.ToCompactString());
			}
		}
	}

	const FSLDebugPresets PlacePresets(TEXT("sl.Teleport.To"), &ReadPlaceNames);

	const FAutoConsoleCommandWithWorldAndArgs TeleportToCommand(
		TEXT("sl.Teleport.To"),
		TEXT("Springt an einen Ort aus DA_DebugTeleports, z. B. sl.Teleport.To Gehweg_Nord"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TeleportToPlace));

	const FAutoConsoleCommandWithWorldAndArgs TeleportAtCommand(
		TEXT("sl.Teleport.At"),
		TEXT("Springt an eine Stelle: X Y Z in cm und Blickrichtung in Grad"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TeleportAt));

	const FAutoConsoleCommandWithWorld TeleportNextCommand(
		TEXT("sl.Teleport.Next"),
		TEXT("Springt an den naechsten Ort der Liste"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&TeleportNext));

	const FAutoConsoleCommandWithWorld TeleportHereCommand(
		TEXT("sl.Teleport.Here"),
		TEXT("Schreibt den eigenen Standort als fertigen Befehl ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&PrintPlace));

	const FAutoConsoleCommandWithWorld TeleportListCommand(
		TEXT("sl.Teleport.List"),
		TEXT("Schreibt alle Orte der Karte ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&ListPlaces));
}

#endif
