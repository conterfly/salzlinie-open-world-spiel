#include "SLGameMode.h"

#include "GameFramework/DefaultPawn.h"
#include "Misc/PackageName.h"
#include "SLLog.h"
#include "SLPlayerController.h"

ASLGameMode::ASLGameMode()
{
	PlayerControllerClass = ASLPlayerController::StaticClass();
}

void ASLGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (DefaultPawnClass != ADefaultPawn::StaticClass())
	{
		// Ein Blueprint oder eine Karte hat schon gewählt.
		return;
	}
	if (UClass* const Loaded = LoadPawnClass())
	{
		DefaultPawnClass = Loaded;
	}
}

UClass* ASLGameMode::LoadPawnClass()
{
	const ASLGameMode* const Defaults = GetDefault<ASLGameMode>();
	if (!Defaults->PawnClass.IsNull() && FPackageName::DoesPackageExist(Defaults->PawnClass.GetLongPackageName()))
	{
		// Synchron ist hier richtig: Ohne Figur kann das Spiel nicht beginnen.
		if (UClass* const Loaded = Defaults->PawnClass.LoadSynchronous())
		{
			return Loaded;
		}
	}
	UE_LOG(LogSLCore, Warning, TEXT("Spielfigur %s fehlt, es gilt %s. Tools/CreateAssets.ps1 legt sie an"), *Defaults->PawnClass.ToString(), *Defaults->FallbackPawnClass.ToString());
	return Defaults->FallbackPawnClass.LoadSynchronous();
}
