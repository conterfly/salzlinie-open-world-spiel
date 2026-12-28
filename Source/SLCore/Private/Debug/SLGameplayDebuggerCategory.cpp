#include "Debug/SLGameplayDebuggerCategory.h"

#if WITH_SL_DEBUG && WITH_GAMEPLAY_DEBUGGER

#include "Debug/SLDebugInfo.h"
#include "Debug/SLDebugTeleporter.h"
#include "GameFramework/PlayerController.h"
#include "GameplayDebugger.h"
#include "Interfaces/SLWorldClock.h"
#include "SLServices.h"

namespace
{
	const FName CategoryName(TEXT("SL"));
}

FSLGameplayDebuggerCategory_SL::FSLGameplayDebuggerCategory_SL()
{
	// Uhrzeit und eigene Figur sind auch ohne Ziel nützlich.
	bShowOnlyWithDebugActor = false;
}

void FSLGameplayDebuggerCategory_SL::Register()
{
	IGameplayDebugger& Debugger = IGameplayDebugger::Get();
	Debugger.RegisterCategory(CategoryName,
		IGameplayDebugger::FOnGetCategory::CreateLambda([]() -> TSharedRef<FGameplayDebuggerCategory> { return MakeShared<FSLGameplayDebuggerCategory_SL>(); }),
		EGameplayDebuggerCategoryState::EnabledInGameAndSimulate, SlotIndex);
	Debugger.NotifyCategoriesChanged();
}

void FSLGameplayDebuggerCategory_SL::Unregister()
{
	if (IGameplayDebugger::IsAvailable())
	{
		IGameplayDebugger& Debugger = IGameplayDebugger::Get();
		Debugger.UnregisterCategory(CategoryName);
		Debugger.NotifyCategoriesChanged();
	}
}

void FSLGameplayDebuggerCategory_SL::CollectData(APlayerController* OwnerPC, AActor* DebugActor)
{
	const ISLWorldClock& Clock = *USLServices::Find<ISLWorldClock>(OwnerPC);
	AddTextLine(FString::Printf(TEXT("{white}Spieltag {yellow}%d{white}, {yellow}%.2f{white} Uhr"), Clock.GetGameDay(), Clock.GetGameHour()));

	const AActor* Shown = DebugActor;
	const ISLDebugInfo* Info = Cast<ISLDebugInfo>(Shown);
	if (Info == nullptr && OwnerPC != nullptr)
	{
		Shown = FSLDebugTeleporter::FindMover(*OwnerPC);
		Info = Cast<ISLDebugInfo>(Shown);
	}
	if (Info == nullptr)
	{
		return;
	}
	AddTextLine(TEXT("{green}") + Shown->GetName());
	TArray<FString> Lines;
	Info->AddDebugLines(Lines);
	for (const FString& Line : Lines)
	{
		AddTextLine(TEXT("{white}") + Line);
	}
}

#endif
