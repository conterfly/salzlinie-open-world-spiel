#include "Input/SLInputComponent.h"

#include "GameFramework/Pawn.h"
#include "Input/SLInputConfig.h"
#include "InputAction.h"
#include "SLPlayerController.h"

const UInputAction* USLInputComponent::FindAction(const FGameplayTag& Tag) const
{
	const USLInputConfig* Config = InputConfig;
	if (Config == nullptr)
	{
		const AActor* const Owner = GetOwner();
		const APawn* const Pawn = Cast<APawn>(Owner);
		const ASLPlayerController* const Controller = Cast<ASLPlayerController>(Pawn != nullptr ? Pawn->GetController() : Owner);
		Config = Controller != nullptr ? Controller->GetInputConfig() : nullptr;
	}
	if (!ensureMsgf(Config != nullptr, TEXT("%s findet keine Eingabe-Konfiguration"), *GetNameSafe(GetOwner())))
	{
		return nullptr;
	}

	const UInputAction* const Action = Config->FindAction(Tag);
	ensureMsgf(Action != nullptr, TEXT("Keine Eingabe-Aktion mit dem Tag %s in %s"), *Tag.ToString(), *GetNameSafe(Config));
	return Action;
}
