#include "Input/SLInputConfig.h"

#include "Engine/Texture2D.h"
#include "InputAction.h"
#include "InputMappingContext.h"

const UInputAction* USLInputConfig::FindAction(const FGameplayTag& Tag) const
{
	// 42 Einträge und nur beim Binden gefragt, eine Karte lohnt nicht.
	const FSLTaggedInputAction* const Found = Actions.FindByPredicate([&Tag](const FSLTaggedInputAction& Item) { return Item.Tag == Tag; });
	return Found != nullptr ? Found->Action.Get() : nullptr;
}

FGameplayTag USLInputConfig::FindTag(const UInputAction* Action) const
{
	const FSLTaggedInputAction* const Found = Action != nullptr
		? Actions.FindByPredicate([Action](const FSLTaggedInputAction& Item) { return Item.Action == Action; })
		: nullptr;
	return Found != nullptr ? Found->Tag : FGameplayTag();
}

TSoftObjectPtr<UTexture2D> USLInputConfig::FindIcon(const FKey& Key) const
{
	if (const TSoftObjectPtr<UTexture2D>* const Icon = KeyIcons.Find(Key))
	{
		return *Icon;
	}
	return Key.IsGamepadKey() || Key.IsMouseButton() ? TSoftObjectPtr<UTexture2D>() : KeyCapIcon;
}

bool USLInputConfig::IsComplete() const
{
	const bool bActions = !Actions.ContainsByPredicate([](const FSLTaggedInputAction& Item) { return !Item.Tag.IsValid() || Item.Action == nullptr; });
	const bool bContexts = !Contexts.ContainsByPredicate([](const FSLInputContextEntry& Item) { return Item.MappingContext == nullptr; });
	return Actions.Num() > 0 && Contexts.Num() > 0 && bActions && bContexts;
}
