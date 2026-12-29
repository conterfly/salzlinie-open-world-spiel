// Konsolenbefehl sl.Material.Set: Nässe, Schmutz, Alter und Dürre der ganzen Karte zum Ansehen, im Spiel und im Editor.

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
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
		bool bKnown = Args.Num() == 2 && Args[0].Equals(SLWorldParams::Drought, ESearchCase::IgnoreCase);
		if (bKnown)
		{
			Materials->SetDrought(FCString::Atof(*Args[1]));
		}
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
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Material.Set Wetness 0.5. Moeglich sind Wetness, Dirt, Age und Drought, je 0 bis 1"));
		}
		for (const ESLSurfaceState State : AllStates)
		{
			UE_LOG(LogSLRender, Display, TEXT("%s = %.2f"), USLMaterialParameterSubsystem::GetParameterName(State), Materials->GetWorldState(State));
		}
		UE_LOG(LogSLRender, Display, TEXT("%s = %.2f"), SLWorldParams::Drought, Materials->GetDrought());
	}

	const FSLDebugPresets StatePresets(TEXT("sl.Material.Set"), { TEXT("Wetness 0"), TEXT("Wetness 0.5"), TEXT("Wetness 1"), TEXT("Dirt 0"), TEXT("Dirt 1"), TEXT("Age 0"), TEXT("Age 1"),
		TEXT("Drought 0"), TEXT("Drought 0.5"), TEXT("Drought 1") });

	const FAutoConsoleCommandWithWorldAndArgs SetCommand(
		TEXT("sl.Material.Set"),
		TEXT("Naesse, Schmutz, Alter oder Duerre der ganzen Karte, z. B. sl.Material.Set Wetness 0.5"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSet));
}

#endif
