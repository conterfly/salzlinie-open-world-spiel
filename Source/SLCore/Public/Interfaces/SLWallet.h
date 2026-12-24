// Schnittstelle ISLWallet. Implementiert von Modul 077.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"

#include "SLWallet.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLWallet : public UInterface
{
	GENERATED_BODY()
};

/** Konto des Spielers. Alle Beträge in Cent. */
class SLCORE_API ISLWallet
{
	GENERATED_BODY()

public:
	/** Kontostand. */
	virtual int64 GetBalanceCents() const = 0;

	/** Bucht einen Betrag, auch negativ. */
	virtual void AddCents(int64 Cents, FGameplayTag Reason) = 0;

	/** Zahlt nur, wenn das Geld reicht. */
	virtual bool TryPay(int64 Cents, FGameplayTag Reason) = 0;
};
