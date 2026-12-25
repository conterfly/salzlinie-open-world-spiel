// Standardbelegung der 42 Aktionen. Daraus entstehen die Assets (Tools/CreateAssets.ps1) und,
// solange diese fehlen, eine gleichwertige Belegung im Speicher.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Input/SLInputTypes.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "Templates/Function.h"

class USLInputConfig;

/** Teil einer Achse, den eine einzelne Taste bedient. */
enum class ESLKeyPart : uint8
{
	/** Taste liefert den ganzen Wert, z. B. ein Stick oder eine einfache Taste. */
	Whole,
	Forward,
	Backward,
	Left,
	Right,
	Up,
	Down
};

struct FSLDefaultAction
{
	FGameplayTag Tag;
	FText DisplayName;
	EInputActionValueType ValueType = EInputActionValueType::Boolean;
	bool bTriggerWhenPaused = false;
};

struct FSLDefaultContext
{
	ESLInputContext Context = ESLInputContext::OnFoot;
	FString Name;
	FText DisplayName;
	int32 Priority = 0;
	bool bBlocksLower = true;
};

struct FSLDefaultKey
{
	ESLInputContext Context = ESLInputContext::OnFoot;
	FGameplayTag Action;

	/** Position auf einer US-Tastatur, siehe FSLKeyboardLayout. */
	FKey Key;

	ESLKeyPart Part = ESLKeyPart::Whole;
	ESLPressType PressType = ESLPressType::Down;
};

class SLCORE_API FSLInputDefaults
{
public:
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static const TArray<FSLDefaultAction>& GetActions();
	static const TArray<FSLDefaultContext>& GetContexts();
	static const TArray<FSLDefaultKey>& GetKeys();

	/** true für analoge Sticks, sie bekommen Totzone und Antwortkurve. */
	static bool IsStick(const FKey& Key);

	/** Eindeutiger Name einer Tastenzuweisung, z. B. OnFoot.Move.Forward.Keyboard */
	static FName MakeMappingName(const FSLDefaultKey& Key);

	/** Baut Aktionen, Kontexte und Konfiguration. nullptr bei einem Fehler. */
	static USLInputConfig* Build(FObjectSource Source);

	/** Wie Build, aber nur im Speicher. */
	static USLInputConfig* BuildTransient(UObject* Outer);
};
