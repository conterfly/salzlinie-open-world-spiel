// Findet das nächste Objekt mit ISLInteractable vor der Figur und benutzt es.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "SLInteractionComponent.generated.h"

class ISLInteractable;
class USLMovementSettings;

/** Neues Ziel oder nullptr. Das HUD zeigt dazu GetPrompt an. */
DECLARE_MULTICAST_DELEGATE_OneParam(FSLInteractTargetChanged, UObject* /*NewTarget*/);

/**
 * Ziele brauchen eine Kollision mit einem beweglichen Objekttyp, z. B. WorldDynamic, PhysicsBody oder Vehicle.
 * Gebäude und Straße sind WorldStatic und werden gar nicht erst durchsucht. ISLInteractable darf am Actor
 * oder an der getroffenen Komponente hängen.
 */
UCLASS(ClassGroup = "SL")
class SLCHARACTER_API USLInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USLInteractionComponent();

	void ApplySettings(const USLMovementSettings& NewSettings);

	/** Sucht nur, solange ein Spieler die Figur steuert. Ausschalten vergisst das Ziel. */
	void SetSearching(bool bSearch);

	/** Sucht sofort und benutzt das Ziel. false, wenn nichts in Reichweite ist. */
	bool Interact();

	/** Actor oder Komponente mit ISLInteractable, sonst nullptr. Höchstens InteractCheckSec alt. */
	UObject* GetTarget() const { return Target.Get(); }

	/** Hinweistext des Ziels, ohne Ziel leer. */
	FText GetPrompt() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	FSLInteractTargetChanged OnTargetChanged;

private:
	void UpdateTarget();
	void SetTarget(UObject* NewTarget);

	/** nullptr, wenn nichts Benutzbares nah, sichtbar und in Blickrichtung ist. */
	UObject* FindTarget() const;

	UPROPERTY(Transient)
	TObjectPtr<const USLMovementSettings> Settings;

	TWeakObjectPtr<UObject> Target;
};
