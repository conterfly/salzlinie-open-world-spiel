// Konsolenbefehl sl.Material.Set: Nässe, Schmutz und Alter der ganzen Karte zum Ansehen, im Spiel und im Editor.

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CString.h"
#include "SLLog.h"
#include "SLMaterialParameterSubsystem.h"

namespace
{
	constexpr ESLSurfaceState AllStates[] = { ESLSurfaceState::Wetness, ESLSurfaceState::Dirt, ESLSurfaceState::Age };

	void RunSet(const TArray<FString>& Args, UWorld* World)
	{
		USLMaterialParameterSubsystem* const Materials = World != nullptr ? World->GetSubsystem<USLMaterialParameterSubsystem>() : nullptr;
		if (Materials == nullptr)
		{
			UE_LOG(LogSLRender, Error, TEXT("Keine Karte offen"));
			return;
		}
		bool bKnown = false;
		for (const ESLSurfaceState State : AllStates)
		{
			if (Args.Num() == 2 && Args[0].Equals(USLMaterialParameterSubsystem::GetParameterName(State), ESearchCase::IgnoreCase))
			{
				Materials->SetWorldState(State, FCString::Atof(*Args[1]));
				bKnown = true;
			}
		}
		if (!bKnown)
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Material.Set Wetness 0.5. Moeglich sind Wetness, Dirt und Age, je 0 bis 1"));
		}
		for (const ESLSurfaceState State : AllStates)
		{
			UE_LOG(LogSLRender, Display, TEXT("%s = %.2f"), USLMaterialParameterSubsystem::GetParameterName(State), Materials->GetWorldState(State));
		}
	}

	const FAutoConsoleCommandWithWorldAndArgs SetCommand(
		TEXT("sl.Material.Set"),
		TEXT("Naesse, Schmutz oder Alter der ganzen Karte, z. B. sl.Material.Set Wetness 0.5"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSet));
}

#endif
