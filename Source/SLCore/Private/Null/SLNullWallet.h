// Ersatz für ISLWallet, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLWallet.h"
#include "UObject/Object.h"

#include "SLNullWallet.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullWallet final : public UObject, public ISLWallet
{
	GENERATED_BODY()

public:
	virtual int64 GetBalanceCents() const override { return 0; }

	virtual void AddCents(int64 Cents, FGameplayTag Reason) override {}

	// Ohne Konto kann niemand bezahlen.
	virtual bool TryPay(int64 Cents, FGameplayTag Reason) override { return false; }
};
