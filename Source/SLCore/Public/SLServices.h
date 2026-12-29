// Dienst-Verzeichnis: verbindet Module über Schnittstellen, ohne dass sie sich kennen (Master 2.3).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "SLServices.generated.h"

/**
 * Ordnet jeder Schnittstelle aus Master 4.1 höchstens einen Anbieter zu.
 * Fehlt er oder wurde er zerstört, liefert Find die Null-Implementierung, nie nullptr.
 * Nur im Game Thread benutzen. Ergebnis nicht über Frames hinweg speichern.
 *
 * Eine Hülle ergänzt den Anbieter, ohne ihn zu verdrängen: Find liefert dann die Hülle, und sie fragt mit FindWrapped den Anbieter.
 * So legt Modul 026 die Nässe über den Untergrund aus Modul 009. Reihenfolge der Anmeldung egal.
 *
 * Beispiel: const float Hour = USLServices::Find<ISLWorldClock>(this)->GetGameHour();
 */
UCLASS()
class SLCORE_API USLServices final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/** Verzeichnis zum Kontext, z. B. einem Actor. Ohne laufendes Spiel nullptr. */
	static USLServices* Get(const UObject* WorldContext);

	/** Dienst zum Kontext. Liefert auch ohne laufendes Spiel die Null-Implementierung. */
	template <typename InterfaceType>
	static InterfaceType* Find(const UObject* WorldContext)
	{
		const USLServices* const Services = Get(WorldContext);
		return Services ? Services->Find<InterfaceType>() : static_cast<InterfaceType*>(FindNull(InterfaceType::UClassType::StaticClass()));
	}

	/** Angemeldeter Dienst oder Null-Implementierung. */
	template <typename InterfaceType>
	InterfaceType* Find() const
	{
		return static_cast<InterfaceType*>(FindAddress(InterfaceType::UClassType::StaticClass()));
	}

	/** Ist ein echter, lebender Anbieter angemeldet? */
	template <typename InterfaceType>
	bool HasProvider() const
	{
		return FindProviderAddress(InterfaceType::UClassType::StaticClass()) != nullptr;
	}

	/**
	 * Meldet einen Anbieter an. Ein zweiter Anbieter wird gemeldet und abgelehnt, der erste bleibt.
	 * Denselben Anbieter erneut anzumelden ist erlaubt.
	 */
	template <typename InterfaceType>
	bool Register(UObject* Provider)
	{
		return AddEntry(Providers, InterfaceType::UClassType::StaticClass(), Provider);
	}

	/** Meldet den Anbieter ab. Ist inzwischen ein anderer angemeldet, passiert nichts. */
	template <typename InterfaceType>
	void Unregister(const UObject* Provider)
	{
		RemoveEntry(Providers, InterfaceType::UClassType::StaticClass(), Provider);
	}

	/** Legt eine Hülle um den Anbieter. Je Schnittstelle höchstens eine, eine zweite wird gemeldet und abgelehnt. */
	template <typename InterfaceType>
	bool RegisterWrapper(UObject* Wrapper)
	{
		return AddEntry(Wrappers, InterfaceType::UClassType::StaticClass(), Wrapper);
	}

	/** Nimmt die Hülle wieder weg. Ist inzwischen eine andere angemeldet, passiert nichts. */
	template <typename InterfaceType>
	void UnregisterWrapper(const UObject* Wrapper)
	{
		RemoveEntry(Wrappers, InterfaceType::UClassType::StaticClass(), Wrapper);
	}

	/** Der Dienst unter der Hülle, sonst die Null-Implementierung. Nur für die Hülle selbst. */
	template <typename InterfaceType>
	InterfaceType* FindWrapped() const
	{
		UClass* const InterfaceClass = InterfaceType::UClassType::StaticClass();
		void* const Address = FindProviderAddress(InterfaceClass);
		return static_cast<InterfaceType*>(Address ? Address : FindNull(InterfaceClass));
	}

	/** Meldet alle Anbieter und Hüllen ab, danach antworten nur noch die Null-Implementierungen. Für Tests, siehe FSLTestWorld. */
	void UnregisterAll();

private:
	struct FProvider
	{
		TWeakObjectPtr<UObject> Object;

		/** Adresse der I-Klasse innerhalb von Object. */
		void* Address = nullptr;
	};

	/** Schlüssel ist die UInterface-Klasse. Native Klassen leben bis zum Programmende. */
	using FProviderMap = TMap<const UClass*, FProvider>;

	static void* FindNull(const UClass* InterfaceClass);
	static void* FindEntry(const FProviderMap& Entries, const UClass* InterfaceClass);
	static bool AddEntry(FProviderMap& Entries, UClass* InterfaceClass, UObject* Provider);
	static void RemoveEntry(FProviderMap& Entries, const UClass* InterfaceClass, const UObject* Provider);
	void* FindAddress(const UClass* InterfaceClass) const;
	void* FindProviderAddress(const UClass* InterfaceClass) const;

	FProviderMap Providers;
	FProviderMap Wrappers;
};
