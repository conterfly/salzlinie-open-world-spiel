#include "Input/SLInputDefaults.h"

#include "EnhancedActionKeyMapping.h"
#include "Input/SLInputConfig.h"
#include "Input/SLInputModifierStick.h"
#include "Input/SLInputTags.h"
#include "Input/SLInputTriggerPress.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "PlayerMappableKeySettings.h"
#include "UObject/EnumProperty.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace
{
	FString GetShortName(const FGameplayTag& Tag)
	{
		const FString Full = Tag.ToString();
		int32 LastDot = INDEX_NONE;
		return Full.FindLastChar(TEXT('.'), LastDot) ? Full.RightChop(LastDot + 1) : Full;
	}

	const FSLDefaultContext* FindDefaultContext(ESLInputContext Context)
	{
		return FSLInputDefaults::GetContexts().FindByPredicate([Context](const FSLDefaultContext& Item) { return Item.Context == Context; });
	}

	const FSLDefaultAction* FindDefaultAction(const FGameplayTag& Tag)
	{
		return FSLInputDefaults::GetActions().FindByPredicate([&Tag](const FSLDefaultAction& Item) { return Item.Tag == Tag; });
	}

	const TCHAR* GetPartName(ESLKeyPart Part)
	{
		switch (Part)
		{
		case ESLKeyPart::Forward: return TEXT("Forward");
		case ESLKeyPart::Backward: return TEXT("Backward");
		case ESLKeyPart::Left: return TEXT("Left");
		case ESLKeyPart::Right: return TEXT("Right");
		case ESLKeyPart::Up: return TEXT("Up");
		case ESLKeyPart::Down: return TEXT("Down");
		default: return TEXT("");
		}
	}

	FText GetPartText(ESLKeyPart Part)
	{
		switch (Part)
		{
		case ESLKeyPart::Forward: return NSLOCTEXT("SLInput", "PartForward", "vor");
		case ESLKeyPart::Backward: return NSLOCTEXT("SLInput", "PartBackward", "zur\u00FCck");
		case ESLKeyPart::Left: return NSLOCTEXT("SLInput", "PartLeft", "links");
		case ESLKeyPart::Right: return NSLOCTEXT("SLInput", "PartRight", "rechts");
		case ESLKeyPart::Up: return NSLOCTEXT("SLInput", "PartUp", "hoch");
		case ESLKeyPart::Down: return NSLOCTEXT("SLInput", "PartDown", "runter");
		default: return FText::GetEmpty();
		}
	}

	FText MakeDisplayName(const FSLDefaultKey& Key, const FSLDefaultAction& Action)
	{
		return Key.Part == ESLKeyPart::Whole
			? Action.DisplayName
			: FText::Format(NSLOCTEXT("SLInput", "ActionWithPart", "{0} ({1})"), Action.DisplayName, GetPartText(Key.Part));
	}

	bool IsNegativePart(ESLKeyPart Part)
	{
		return Part == ESLKeyPart::Backward || Part == ESLKeyPart::Left || Part == ESLKeyPart::Down;
	}

	bool IsVerticalPart(ESLKeyPart Part)
	{
		return Part == ESLKeyPart::Forward || Part == ESLKeyPart::Backward || Part == ESLKeyPart::Up || Part == ESLKeyPart::Down;
	}

	/**
	 * Gibt der Zuweisung einen eigenen Namen, unter dem der Spieler sie umbelegt.
	 * Die Engine bietet dafür keine Setter, deshalb der Weg über Reflection wie im Details-Fenster.
	 */
	bool SetMappingName(FEnhancedActionKeyMapping& Mapping, UObject& Outer, FName Name, const FText& DisplayName, const FText& Category)
	{
		const UScriptStruct* const Struct = FEnhancedActionKeyMapping::StaticStruct();
		// [PRÜFEN] Beide Namen sind für UE 5.8 belegt, für 5.9 zeigt es der erste Testlauf.
		const FEnumProperty* const Behavior = FindFProperty<FEnumProperty>(Struct, TEXT("SettingBehavior"));
		const FObjectPropertyBase* const Settings = FindFProperty<FObjectPropertyBase>(Struct, TEXT("PlayerMappableKeySettings"));
		if (!ensureMsgf(Behavior != nullptr && Settings != nullptr, TEXT("FEnhancedActionKeyMapping hat andere Felder als erwartet, Umbelegen geht nicht")))
		{
			return false;
		}

		UPlayerMappableKeySettings* const KeySettings = NewObject<UPlayerMappableKeySettings>(&Outer);
		KeySettings->Name = Name;
		KeySettings->DisplayName = DisplayName;
		KeySettings->DisplayCategory = Category;

		Behavior->GetUnderlyingProperty()->SetIntPropertyValue(
			Behavior->ContainerPtrToValuePtr<void>(&Mapping), static_cast<uint64>(EPlayerMappableKeySettingBehaviors::OverrideSettings));
		Settings->SetObjectPropertyValue_InContainer(&Mapping, KeySettings);
		return Mapping.GetMappingName() == Name;
	}

	void FillAction(UInputAction& Action, const FSLDefaultAction& Default)
	{
		Action.ActionDescription = Default.DisplayName;
		Action.ValueType = Default.ValueType;
		Action.bTriggerWhenPaused = Default.bTriggerWhenPaused;
		// Vorrang regelt allein der Kontextstapel. Sonst ginge beim Zielen die Taschenlampe verloren,
		// weil Schulterwechsel (halten) und Taschenlampe (tippen) auf derselben Taste liegen.
		Action.bConsumeInput = false;
		if (Default.ValueType != EInputActionValueType::Boolean)
		{
			// Gegenläufige Tasten wie W und S heben sich so auf.
			Action.AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
		}
	}

	bool FillContext(UInputMappingContext& Context, const FSLDefaultContext& Default, TConstArrayView<FSLTaggedInputAction> Actions)
	{
		bool bOk = true;
		for (const FSLDefaultKey& Key : FSLInputDefaults::GetKeys())
		{
			if (Key.Context != Default.Context)
			{
				continue;
			}
			const FSLTaggedInputAction* const Tagged = Actions.FindByPredicate([&Key](const FSLTaggedInputAction& Item) { return Item.Tag == Key.Action; });
			const FSLDefaultAction* const Action = FindDefaultAction(Key.Action);
			if (!ensureMsgf(Tagged != nullptr && Action != nullptr, TEXT("Aktion %s fehlt in der Tabelle"), *Key.Action.ToString()))
			{
				bOk = false;
				continue;
			}

			FEnhancedActionKeyMapping& Mapping = Context.MapKey(Tagged->Action, Key.Key);

			// Reihenfolge zählt: erst die Achse wählen, dann das Vorzeichen drehen.
			if (Action->ValueType == EInputActionValueType::Axis2D && IsVerticalPart(Key.Part))
			{
				UInputModifierSwizzleAxis* const Swizzle = NewObject<UInputModifierSwizzleAxis>(&Context);
				Swizzle->Order = EInputAxisSwizzle::YXZ;
				Mapping.Modifiers.Add(Swizzle);
			}
			if (IsNegativePart(Key.Part))
			{
				Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(&Context));
			}
			if (FSLInputDefaults::IsStick(Key.Key))
			{
				Mapping.Modifiers.Add(NewObject<USLInputModifierStick>(&Context));
			}
			if (Key.PressType != ESLPressType::Down)
			{
				USLInputTriggerPress* const Trigger = NewObject<USLInputTriggerPress>(&Context);
				Trigger->PressType = Key.PressType;
				Mapping.Triggers.Add(Trigger);
			}
			bOk &= SetMappingName(Mapping, Context, FSLInputDefaults::MakeMappingName(Key), MakeDisplayName(Key, *Action), Default.DisplayName);
		}
		return bOk;
	}
}

const TArray<FSLDefaultAction>& FSLInputDefaults::GetActions()
{
	// Erst beim ersten Aufruf gefüllt, dann sind die nativen Tags sicher angemeldet.
	static const TArray<FSLDefaultAction> Actions = {
		{ SLInputTags::Move, NSLOCTEXT("SLInput", "Move", "Bewegen"), EInputActionValueType::Axis2D, false },
		{ SLInputTags::Look, NSLOCTEXT("SLInput", "Look", "Umsehen"), EInputActionValueType::Axis2D, false },
		{ SLInputTags::Jump, NSLOCTEXT("SLInput", "Jump", "Springen"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Sprint, NSLOCTEXT("SLInput", "Sprint", "Sprinten"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Crouch, NSLOCTEXT("SLInput", "Crouch", "Ducken"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Interact, NSLOCTEXT("SLInput", "Interact", "Interagieren"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Cover, NSLOCTEXT("SLInput", "Cover", "Deckung"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Attack, NSLOCTEXT("SLInput", "Attack", "Angreifen"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Aim, NSLOCTEXT("SLInput", "Aim", "Zielen"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Reload, NSLOCTEXT("SLInput", "Reload", "Nachladen"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Dodge, NSLOCTEXT("SLInput", "Dodge", "Ausweichen"), EInputActionValueType::Boolean, false },
		{ SLInputTags::WeaponWheel, NSLOCTEXT("SLInput", "WeaponWheel", "Waffenrad"), EInputActionValueType::Boolean, false },
		{ SLInputTags::NextWeapon, NSLOCTEXT("SLInput", "NextWeapon", "N\u00E4chste Waffe"), EInputActionValueType::Boolean, false },
		{ SLInputTags::PrevWeapon, NSLOCTEXT("SLInput", "PrevWeapon", "Vorherige Waffe"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Special, NSLOCTEXT("SLInput", "Special", "Spezialf\u00E4higkeit"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Phone, NSLOCTEXT("SLInput", "Phone", "Handy"), EInputActionValueType::Boolean, false },
		{ SLInputTags::CharacterWheel, NSLOCTEXT("SLInput", "CharacterWheel", "Figur wechseln"), EInputActionValueType::Boolean, false },
		{ SLInputTags::CameraMode, NSLOCTEXT("SLInput", "CameraMode", "Kamera wechseln"), EInputActionValueType::Boolean, false },
		{ SLInputTags::LookBehind, NSLOCTEXT("SLInput", "LookBehind", "Nach hinten sehen"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Map, NSLOCTEXT("SLInput", "Map", "Karte"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Pause, NSLOCTEXT("SLInput", "Pause", "Pause"), EInputActionValueType::Boolean, true },
		{ SLInputTags::Flashlight, NSLOCTEXT("SLInput", "Flashlight", "Taschenlampe"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Holster, NSLOCTEXT("SLInput", "Holster", "Waffe wegstecken"), EInputActionValueType::Boolean, false },
		{ SLInputTags::SwapShoulder, NSLOCTEXT("SLInput", "SwapShoulder", "Schulter wechseln"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Throttle, NSLOCTEXT("SLInput", "Throttle", "Gas geben"), EInputActionValueType::Axis1D, false },
		{ SLInputTags::Brake, NSLOCTEXT("SLInput", "Brake", "Bremsen"), EInputActionValueType::Axis1D, false },
		{ SLInputTags::Steer, NSLOCTEXT("SLInput", "Steer", "Lenken"), EInputActionValueType::Axis1D, false },
		{ SLInputTags::Handbrake, NSLOCTEXT("SLInput", "Handbrake", "Handbremse"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Horn, NSLOCTEXT("SLInput", "Horn", "Hupen"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Headlights, NSLOCTEXT("SLInput", "Headlights", "Scheinwerfer"), EInputActionValueType::Boolean, false },
		{ SLInputTags::RadioNext, NSLOCTEXT("SLInput", "RadioNext", "N\u00E4chster Sender"), EInputActionValueType::Boolean, false },
		{ SLInputTags::Lean, NSLOCTEXT("SLInput", "Lean", "Gewicht verlagern"), EInputActionValueType::Axis1D, false },
		{ SLInputTags::Pitch, NSLOCTEXT("SLInput", "Pitch", "Nase heben und senken"), EInputActionValueType::Axis1D, false },
		{ SLInputTags::Roll, NSLOCTEXT("SLInput", "Roll", "Rollen"), EInputActionValueType::Axis1D, false },
		{ SLInputTags::Yaw, NSLOCTEXT("SLInput", "Yaw", "Gieren"), EInputActionValueType::Axis1D, false },
		{ SLInputTags::LandingGear, NSLOCTEXT("SLInput", "LandingGear", "Fahrwerk"), EInputActionValueType::Boolean, false },
		{ SLInputTags::SwimVertical, NSLOCTEXT("SLInput", "SwimVertical", "Auf- und abtauchen"), EInputActionValueType::Axis1D, false },
		{ SLInputTags::Navigate, NSLOCTEXT("SLInput", "Navigate", "Auswahl bewegen"), EInputActionValueType::Axis2D, true },
		{ SLInputTags::Confirm, NSLOCTEXT("SLInput", "Confirm", "Best\u00E4tigen"), EInputActionValueType::Boolean, true },
		{ SLInputTags::Back, NSLOCTEXT("SLInput", "Back", "Zur\u00FCck"), EInputActionValueType::Boolean, true },
		{ SLInputTags::TabPrev, NSLOCTEXT("SLInput", "TabPrev", "Vorheriger Reiter"), EInputActionValueType::Boolean, true },
		{ SLInputTags::TabNext, NSLOCTEXT("SLInput", "TabNext", "N\u00E4chster Reiter"), EInputActionValueType::Boolean, true },
	};
	return Actions;
}

const TArray<FSLDefaultContext>& FSLInputDefaults::GetContexts()
{
	// Die vier Grundkontexte und das Menü verdecken alles darunter. Zielen ergänzt nur.
	static const TArray<FSLDefaultContext> Contexts = {
		{ ESLInputContext::OnFoot, TEXT("OnFoot"), NSLOCTEXT("SLInput", "ContextOnFoot", "Zu Fu\u00DF"), 0, true },
		{ ESLInputContext::Vehicle, TEXT("Vehicle"), NSLOCTEXT("SLInput", "ContextVehicle", "Fahrzeug"), 0, true },
		{ ESLInputContext::Air, TEXT("Air"), NSLOCTEXT("SLInput", "ContextAir", "Luft"), 0, true },
		{ ESLInputContext::Water, TEXT("Water"), NSLOCTEXT("SLInput", "ContextWater", "Wasser"), 0, true },
		{ ESLInputContext::Aim, TEXT("Aim"), NSLOCTEXT("SLInput", "ContextAim", "Zielen"), 10, false },
		{ ESLInputContext::UI, TEXT("UI"), NSLOCTEXT("SLInput", "ContextUI", "Men\u00FC"), 100, true },
	};
	return Contexts;
}

const TArray<FSLDefaultKey>& FSLInputDefaults::GetKeys()
{
	static const TArray<FSLDefaultKey> Keys = {
		// Zu Fuß
		{ ESLInputContext::OnFoot, SLInputTags::Move, EKeys::W, ESLKeyPart::Forward },
		{ ESLInputContext::OnFoot, SLInputTags::Move, EKeys::S, ESLKeyPart::Backward },
		{ ESLInputContext::OnFoot, SLInputTags::Move, EKeys::A, ESLKeyPart::Left },
		{ ESLInputContext::OnFoot, SLInputTags::Move, EKeys::D, ESLKeyPart::Right },
		{ ESLInputContext::OnFoot, SLInputTags::Move, EKeys::Gamepad_Left2D },
		{ ESLInputContext::OnFoot, SLInputTags::Look, EKeys::Mouse2D },
		{ ESLInputContext::OnFoot, SLInputTags::Look, EKeys::Gamepad_Right2D },
		{ ESLInputContext::OnFoot, SLInputTags::Interact, EKeys::E },
		{ ESLInputContext::OnFoot, SLInputTags::Interact, EKeys::Gamepad_FaceButton_Top },
		{ ESLInputContext::OnFoot, SLInputTags::CameraMode, EKeys::C },
		{ ESLInputContext::OnFoot, SLInputTags::CameraMode, EKeys::Gamepad_Special_Left, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::OnFoot, SLInputTags::Map, EKeys::M },
		{ ESLInputContext::OnFoot, SLInputTags::Map, EKeys::Gamepad_Special_Left, ESLKeyPart::Whole, ESLPressType::Hold },
		{ ESLInputContext::OnFoot, SLInputTags::Pause, EKeys::Escape },
		{ ESLInputContext::OnFoot, SLInputTags::Pause, EKeys::Gamepad_Special_Right },
		{ ESLInputContext::OnFoot, SLInputTags::LookBehind, EKeys::MiddleMouseButton },
		{ ESLInputContext::OnFoot, SLInputTags::LookBehind, EKeys::Gamepad_DPad_Left },
		{ ESLInputContext::OnFoot, SLInputTags::Special, EKeys::X },
		{ ESLInputContext::OnFoot, SLInputTags::Special, EKeys::Gamepad_RightThumbstick },
		{ ESLInputContext::OnFoot, SLInputTags::Jump, EKeys::SpaceBar },
		{ ESLInputContext::OnFoot, SLInputTags::Jump, EKeys::Gamepad_FaceButton_Bottom },
		{ ESLInputContext::OnFoot, SLInputTags::Sprint, EKeys::LeftShift },
		{ ESLInputContext::OnFoot, SLInputTags::Sprint, EKeys::Gamepad_LeftThumbstick },
		{ ESLInputContext::OnFoot, SLInputTags::Crouch, EKeys::LeftControl },
		{ ESLInputContext::OnFoot, SLInputTags::Crouch, EKeys::Gamepad_FaceButton_Right, ESLKeyPart::Whole, ESLPressType::Hold },
		{ ESLInputContext::OnFoot, SLInputTags::Dodge, EKeys::LeftAlt },
		{ ESLInputContext::OnFoot, SLInputTags::Dodge, EKeys::Gamepad_FaceButton_Right, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::OnFoot, SLInputTags::Cover, EKeys::Q },
		{ ESLInputContext::OnFoot, SLInputTags::Cover, EKeys::Gamepad_RightShoulder },
		{ ESLInputContext::OnFoot, SLInputTags::Attack, EKeys::LeftMouseButton },
		{ ESLInputContext::OnFoot, SLInputTags::Attack, EKeys::Gamepad_RightTrigger },
		{ ESLInputContext::OnFoot, SLInputTags::Aim, EKeys::RightMouseButton },
		{ ESLInputContext::OnFoot, SLInputTags::Aim, EKeys::Gamepad_LeftTrigger },
		{ ESLInputContext::OnFoot, SLInputTags::Reload, EKeys::R },
		{ ESLInputContext::OnFoot, SLInputTags::Reload, EKeys::Gamepad_FaceButton_Left, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::OnFoot, SLInputTags::Holster, EKeys::H },
		{ ESLInputContext::OnFoot, SLInputTags::Holster, EKeys::Gamepad_FaceButton_Left, ESLKeyPart::Whole, ESLPressType::Hold },
		{ ESLInputContext::OnFoot, SLInputTags::WeaponWheel, EKeys::Tab },
		{ ESLInputContext::OnFoot, SLInputTags::WeaponWheel, EKeys::Gamepad_LeftShoulder, ESLKeyPart::Whole, ESLPressType::Hold },
		{ ESLInputContext::OnFoot, SLInputTags::NextWeapon, EKeys::MouseScrollDown },
		{ ESLInputContext::OnFoot, SLInputTags::NextWeapon, EKeys::Gamepad_LeftShoulder, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::OnFoot, SLInputTags::PrevWeapon, EKeys::MouseScrollUp },
		{ ESLInputContext::OnFoot, SLInputTags::PrevWeapon, EKeys::Gamepad_DPad_Down, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::OnFoot, SLInputTags::CharacterWheel, EKeys::G },
		{ ESLInputContext::OnFoot, SLInputTags::CharacterWheel, EKeys::Gamepad_DPad_Down, ESLKeyPart::Whole, ESLPressType::Hold },
		{ ESLInputContext::OnFoot, SLInputTags::Phone, EKeys::T },
		{ ESLInputContext::OnFoot, SLInputTags::Phone, EKeys::Gamepad_DPad_Up },
		{ ESLInputContext::OnFoot, SLInputTags::Flashlight, EKeys::F },
		{ ESLInputContext::OnFoot, SLInputTags::Flashlight, EKeys::Gamepad_DPad_Right, ESLKeyPart::Whole, ESLPressType::Tap },

		// Fahrzeug
		{ ESLInputContext::Vehicle, SLInputTags::Throttle, EKeys::W },
		{ ESLInputContext::Vehicle, SLInputTags::Throttle, EKeys::Gamepad_RightTriggerAxis },
		{ ESLInputContext::Vehicle, SLInputTags::Brake, EKeys::S },
		{ ESLInputContext::Vehicle, SLInputTags::Brake, EKeys::Gamepad_LeftTriggerAxis },
		{ ESLInputContext::Vehicle, SLInputTags::Steer, EKeys::A, ESLKeyPart::Left },
		{ ESLInputContext::Vehicle, SLInputTags::Steer, EKeys::D, ESLKeyPart::Right },
		{ ESLInputContext::Vehicle, SLInputTags::Steer, EKeys::Gamepad_LeftX },
		{ ESLInputContext::Vehicle, SLInputTags::Lean, EKeys::LeftShift, ESLKeyPart::Forward },
		{ ESLInputContext::Vehicle, SLInputTags::Lean, EKeys::LeftControl, ESLKeyPart::Backward },
		{ ESLInputContext::Vehicle, SLInputTags::Lean, EKeys::Gamepad_LeftY },
		{ ESLInputContext::Vehicle, SLInputTags::Look, EKeys::Mouse2D },
		{ ESLInputContext::Vehicle, SLInputTags::Look, EKeys::Gamepad_Right2D },
		{ ESLInputContext::Vehicle, SLInputTags::Interact, EKeys::E },
		{ ESLInputContext::Vehicle, SLInputTags::Interact, EKeys::Gamepad_FaceButton_Top },
		{ ESLInputContext::Vehicle, SLInputTags::CameraMode, EKeys::C },
		{ ESLInputContext::Vehicle, SLInputTags::CameraMode, EKeys::Gamepad_Special_Left, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::Vehicle, SLInputTags::Map, EKeys::M },
		{ ESLInputContext::Vehicle, SLInputTags::Map, EKeys::Gamepad_Special_Left, ESLKeyPart::Whole, ESLPressType::Hold },
		{ ESLInputContext::Vehicle, SLInputTags::Pause, EKeys::Escape },
		{ ESLInputContext::Vehicle, SLInputTags::Pause, EKeys::Gamepad_Special_Right },
		{ ESLInputContext::Vehicle, SLInputTags::LookBehind, EKeys::MiddleMouseButton },
		{ ESLInputContext::Vehicle, SLInputTags::LookBehind, EKeys::Gamepad_DPad_Left },
		{ ESLInputContext::Vehicle, SLInputTags::Special, EKeys::X },
		{ ESLInputContext::Vehicle, SLInputTags::Special, EKeys::Gamepad_RightThumbstick },
		{ ESLInputContext::Vehicle, SLInputTags::Handbrake, EKeys::SpaceBar },
		{ ESLInputContext::Vehicle, SLInputTags::Handbrake, EKeys::Gamepad_RightShoulder },
		{ ESLInputContext::Vehicle, SLInputTags::Horn, EKeys::H },
		{ ESLInputContext::Vehicle, SLInputTags::Horn, EKeys::Gamepad_LeftThumbstick },
		{ ESLInputContext::Vehicle, SLInputTags::Headlights, EKeys::F },
		{ ESLInputContext::Vehicle, SLInputTags::Headlights, EKeys::Gamepad_DPad_Right, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::Vehicle, SLInputTags::RadioNext, EKeys::R },
		{ ESLInputContext::Vehicle, SLInputTags::RadioNext, EKeys::Gamepad_FaceButton_Left },
		{ ESLInputContext::Vehicle, SLInputTags::Attack, EKeys::LeftMouseButton },
		{ ESLInputContext::Vehicle, SLInputTags::Attack, EKeys::Gamepad_FaceButton_Right },
		{ ESLInputContext::Vehicle, SLInputTags::Aim, EKeys::RightMouseButton },
		{ ESLInputContext::Vehicle, SLInputTags::Aim, EKeys::Gamepad_LeftShoulder },
		{ ESLInputContext::Vehicle, SLInputTags::NextWeapon, EKeys::MouseScrollDown },
		{ ESLInputContext::Vehicle, SLInputTags::NextWeapon, EKeys::Gamepad_DPad_Down, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::Vehicle, SLInputTags::CharacterWheel, EKeys::G },
		{ ESLInputContext::Vehicle, SLInputTags::CharacterWheel, EKeys::Gamepad_DPad_Down, ESLKeyPart::Whole, ESLPressType::Hold },
		{ ESLInputContext::Vehicle, SLInputTags::Phone, EKeys::T },
		{ ESLInputContext::Vehicle, SLInputTags::Phone, EKeys::Gamepad_DPad_Up },

		// Luft
		{ ESLInputContext::Air, SLInputTags::Throttle, EKeys::W },
		{ ESLInputContext::Air, SLInputTags::Throttle, EKeys::Gamepad_RightTriggerAxis },
		{ ESLInputContext::Air, SLInputTags::Brake, EKeys::S },
		{ ESLInputContext::Air, SLInputTags::Brake, EKeys::Gamepad_LeftTriggerAxis },
		{ ESLInputContext::Air, SLInputTags::Yaw, EKeys::A, ESLKeyPart::Left },
		{ ESLInputContext::Air, SLInputTags::Yaw, EKeys::D, ESLKeyPart::Right },
		{ ESLInputContext::Air, SLInputTags::Yaw, EKeys::Gamepad_LeftShoulder, ESLKeyPart::Left },
		{ ESLInputContext::Air, SLInputTags::Yaw, EKeys::Gamepad_RightShoulder, ESLKeyPart::Right },
		{ ESLInputContext::Air, SLInputTags::Pitch, EKeys::Up, ESLKeyPart::Up },
		{ ESLInputContext::Air, SLInputTags::Pitch, EKeys::Down, ESLKeyPart::Down },
		{ ESLInputContext::Air, SLInputTags::Pitch, EKeys::Gamepad_LeftY },
		{ ESLInputContext::Air, SLInputTags::Roll, EKeys::Left, ESLKeyPart::Left },
		{ ESLInputContext::Air, SLInputTags::Roll, EKeys::Right, ESLKeyPart::Right },
		{ ESLInputContext::Air, SLInputTags::Roll, EKeys::Gamepad_LeftX },
		{ ESLInputContext::Air, SLInputTags::Look, EKeys::Mouse2D },
		{ ESLInputContext::Air, SLInputTags::Look, EKeys::Gamepad_Right2D },
		{ ESLInputContext::Air, SLInputTags::Interact, EKeys::E },
		{ ESLInputContext::Air, SLInputTags::Interact, EKeys::Gamepad_FaceButton_Top },
		{ ESLInputContext::Air, SLInputTags::CameraMode, EKeys::C },
		{ ESLInputContext::Air, SLInputTags::CameraMode, EKeys::Gamepad_Special_Left, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::Air, SLInputTags::Map, EKeys::M },
		{ ESLInputContext::Air, SLInputTags::Map, EKeys::Gamepad_Special_Left, ESLKeyPart::Whole, ESLPressType::Hold },
		{ ESLInputContext::Air, SLInputTags::Pause, EKeys::Escape },
		{ ESLInputContext::Air, SLInputTags::Pause, EKeys::Gamepad_Special_Right },
		{ ESLInputContext::Air, SLInputTags::LookBehind, EKeys::MiddleMouseButton },
		{ ESLInputContext::Air, SLInputTags::LookBehind, EKeys::Gamepad_DPad_Left },
		{ ESLInputContext::Air, SLInputTags::Special, EKeys::X },
		{ ESLInputContext::Air, SLInputTags::Special, EKeys::Gamepad_RightThumbstick },
		{ ESLInputContext::Air, SLInputTags::LandingGear, EKeys::G },
		{ ESLInputContext::Air, SLInputTags::LandingGear, EKeys::Gamepad_LeftThumbstick },
		{ ESLInputContext::Air, SLInputTags::Attack, EKeys::LeftMouseButton },
		{ ESLInputContext::Air, SLInputTags::Attack, EKeys::Gamepad_FaceButton_Bottom },
		{ ESLInputContext::Air, SLInputTags::Headlights, EKeys::F },
		{ ESLInputContext::Air, SLInputTags::Headlights, EKeys::Gamepad_DPad_Right, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::Air, SLInputTags::RadioNext, EKeys::R },
		{ ESLInputContext::Air, SLInputTags::RadioNext, EKeys::Gamepad_FaceButton_Left },
		{ ESLInputContext::Air, SLInputTags::Phone, EKeys::T },
		{ ESLInputContext::Air, SLInputTags::Phone, EKeys::Gamepad_DPad_Up },

		// Wasser
		{ ESLInputContext::Water, SLInputTags::Move, EKeys::W, ESLKeyPart::Forward },
		{ ESLInputContext::Water, SLInputTags::Move, EKeys::S, ESLKeyPart::Backward },
		{ ESLInputContext::Water, SLInputTags::Move, EKeys::A, ESLKeyPart::Left },
		{ ESLInputContext::Water, SLInputTags::Move, EKeys::D, ESLKeyPart::Right },
		{ ESLInputContext::Water, SLInputTags::Move, EKeys::Gamepad_Left2D },
		{ ESLInputContext::Water, SLInputTags::Look, EKeys::Mouse2D },
		{ ESLInputContext::Water, SLInputTags::Look, EKeys::Gamepad_Right2D },
		{ ESLInputContext::Water, SLInputTags::Interact, EKeys::E },
		{ ESLInputContext::Water, SLInputTags::Interact, EKeys::Gamepad_FaceButton_Top },
		{ ESLInputContext::Water, SLInputTags::CameraMode, EKeys::C },
		{ ESLInputContext::Water, SLInputTags::CameraMode, EKeys::Gamepad_Special_Left, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::Water, SLInputTags::Map, EKeys::M },
		{ ESLInputContext::Water, SLInputTags::Map, EKeys::Gamepad_Special_Left, ESLKeyPart::Whole, ESLPressType::Hold },
		{ ESLInputContext::Water, SLInputTags::Pause, EKeys::Escape },
		{ ESLInputContext::Water, SLInputTags::Pause, EKeys::Gamepad_Special_Right },
		{ ESLInputContext::Water, SLInputTags::LookBehind, EKeys::MiddleMouseButton },
		{ ESLInputContext::Water, SLInputTags::LookBehind, EKeys::Gamepad_DPad_Left },
		{ ESLInputContext::Water, SLInputTags::Special, EKeys::X },
		{ ESLInputContext::Water, SLInputTags::Special, EKeys::Gamepad_RightThumbstick },
		{ ESLInputContext::Water, SLInputTags::SwimVertical, EKeys::SpaceBar, ESLKeyPart::Up },
		{ ESLInputContext::Water, SLInputTags::SwimVertical, EKeys::LeftControl, ESLKeyPart::Down },
		{ ESLInputContext::Water, SLInputTags::SwimVertical, EKeys::Gamepad_FaceButton_Bottom, ESLKeyPart::Up },
		{ ESLInputContext::Water, SLInputTags::SwimVertical, EKeys::Gamepad_FaceButton_Right, ESLKeyPart::Down },
		{ ESLInputContext::Water, SLInputTags::Sprint, EKeys::LeftShift },
		{ ESLInputContext::Water, SLInputTags::Sprint, EKeys::Gamepad_LeftThumbstick },
		{ ESLInputContext::Water, SLInputTags::Attack, EKeys::LeftMouseButton },
		{ ESLInputContext::Water, SLInputTags::Attack, EKeys::Gamepad_RightTrigger },
		{ ESLInputContext::Water, SLInputTags::Flashlight, EKeys::F },
		{ ESLInputContext::Water, SLInputTags::Flashlight, EKeys::Gamepad_DPad_Right, ESLKeyPart::Whole, ESLPressType::Tap },
		{ ESLInputContext::Water, SLInputTags::CharacterWheel, EKeys::G },
		{ ESLInputContext::Water, SLInputTags::CharacterWheel, EKeys::Gamepad_DPad_Down, ESLKeyPart::Whole, ESLPressType::Hold },

		// Zielen
		{ ESLInputContext::Aim, SLInputTags::SwapShoulder, EKeys::V },
		{ ESLInputContext::Aim, SLInputTags::SwapShoulder, EKeys::Gamepad_DPad_Right, ESLKeyPart::Whole, ESLPressType::Hold },

		// Menü
		{ ESLInputContext::UI, SLInputTags::Navigate, EKeys::Up, ESLKeyPart::Up },
		{ ESLInputContext::UI, SLInputTags::Navigate, EKeys::Down, ESLKeyPart::Down },
		{ ESLInputContext::UI, SLInputTags::Navigate, EKeys::Left, ESLKeyPart::Left },
		{ ESLInputContext::UI, SLInputTags::Navigate, EKeys::Right, ESLKeyPart::Right },
		{ ESLInputContext::UI, SLInputTags::Navigate, EKeys::Gamepad_DPad_Up, ESLKeyPart::Up },
		{ ESLInputContext::UI, SLInputTags::Navigate, EKeys::Gamepad_DPad_Down, ESLKeyPart::Down },
		{ ESLInputContext::UI, SLInputTags::Navigate, EKeys::Gamepad_DPad_Left, ESLKeyPart::Left },
		{ ESLInputContext::UI, SLInputTags::Navigate, EKeys::Gamepad_DPad_Right, ESLKeyPart::Right },
		{ ESLInputContext::UI, SLInputTags::Navigate, EKeys::Gamepad_Left2D },
		{ ESLInputContext::UI, SLInputTags::Confirm, EKeys::Enter },
		{ ESLInputContext::UI, SLInputTags::Confirm, EKeys::Gamepad_FaceButton_Bottom },
		{ ESLInputContext::UI, SLInputTags::Back, EKeys::Escape },
		{ ESLInputContext::UI, SLInputTags::Back, EKeys::Gamepad_FaceButton_Right },
		{ ESLInputContext::UI, SLInputTags::TabPrev, EKeys::Q },
		{ ESLInputContext::UI, SLInputTags::TabPrev, EKeys::Gamepad_LeftShoulder },
		{ ESLInputContext::UI, SLInputTags::TabNext, EKeys::E },
		{ ESLInputContext::UI, SLInputTags::TabNext, EKeys::Gamepad_RightShoulder },
	};
	return Keys;
}

bool FSLInputDefaults::IsStick(const FKey& Key)
{
	return Key == EKeys::Gamepad_Left2D || Key == EKeys::Gamepad_Right2D
		|| Key == EKeys::Gamepad_LeftX || Key == EKeys::Gamepad_LeftY
		|| Key == EKeys::Gamepad_RightX || Key == EKeys::Gamepad_RightY;
}

FName FSLInputDefaults::MakeMappingName(const FSLDefaultKey& Key)
{
	const FSLDefaultContext* const Context = FindDefaultContext(Key.Context);
	FString Name = FString::Printf(TEXT("%s.%s"), Context != nullptr ? *Context->Name : TEXT("Unknown"), *GetShortName(Key.Action));
	if (Key.Part != ESLKeyPart::Whole)
	{
		Name += TEXT(".");
		Name += GetPartName(Key.Part);
	}
	Name += Key.Key.IsGamepadKey() ? TEXT(".Gamepad") : TEXT(".Keyboard");
	return FName(*Name);
}

USLInputConfig* FSLInputDefaults::Build(FObjectSource Source)
{
	bool bFillConfig = false;
	USLInputConfig* const Config = Cast<USLInputConfig>(Source(USLInputConfig::StaticClass(), TEXT("DA_InputConfig_Default"), bFillConfig));
	if (Config == nullptr)
	{
		return nullptr;
	}

	TArray<FSLTaggedInputAction> Actions;
	for (const FSLDefaultAction& Default : GetActions())
	{
		bool bFill = false;
		UInputAction* const Action = Cast<UInputAction>(Source(UInputAction::StaticClass(), TEXT("IA_") + GetShortName(Default.Tag), bFill));
		if (Action == nullptr)
		{
			return nullptr;
		}
		if (bFill)
		{
			FillAction(*Action, Default);
		}
		FSLTaggedInputAction& Tagged = Actions.AddDefaulted_GetRef();
		Tagged.Tag = Default.Tag;
		Tagged.Action = Action;
	}

	TArray<FSLInputContextEntry> Contexts;
	for (const FSLDefaultContext& Default : GetContexts())
	{
		bool bFill = false;
		UInputMappingContext* const Context = Cast<UInputMappingContext>(Source(UInputMappingContext::StaticClass(), TEXT("IMC_") + Default.Name, bFill));
		if (Context == nullptr || (bFill && !FillContext(*Context, Default, Actions)))
		{
			return nullptr;
		}
		FSLInputContextEntry& Entry = Contexts.AddDefaulted_GetRef();
		Entry.Context = Default.Context;
		Entry.MappingContext = Context;
		Entry.Priority = Default.Priority;
		Entry.bBlocksLower = Default.bBlocksLower;
	}

	if (bFillConfig)
	{
		Config->Actions = MoveTemp(Actions);
		Config->Contexts = MoveTemp(Contexts);
		Config->DefaultContext = ESLInputContext::OnFoot;
		Config->BufferedActions.Reset();
		Config->BufferedActions.AddTag(SLInputTags::Jump);
		Config->BufferedActions.AddTag(SLInputTags::Interact);
	}
	return Config;
}

USLInputConfig* FSLInputDefaults::BuildTransient(UObject* Outer)
{
	UObject* const SafeOuter = Outer != nullptr ? Outer : static_cast<UObject*>(GetTransientPackage());
	return Build([SafeOuter](UClass* Class, const FString& Name, bool& bOutFill)
	{
		bOutFill = true;
		// Ohne festen Namen, damit ein zweiter Aufruf mit demselben Besitzer nichts überschreibt.
		return NewObject<UObject>(SafeOuter, Class, NAME_None, RF_Transient);
	});
}
