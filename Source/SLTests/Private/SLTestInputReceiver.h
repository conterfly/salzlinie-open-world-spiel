// Zählt ausgelöste Eingabe-Aktionen für Tests.

#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "UObject/Object.h"

#include "SLTestInputReceiver.generated.h"

UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLTestInputReceiver final : public UObject
{
	GENERATED_BODY()

public:
	void OnFirst() { ++FirstCount; }
	void OnSecond() { ++SecondCount; }

	void OnMove(const FInputActionValue& Value)
	{
		++MoveCount;
		LastMove = Value.Get<FVector2D>();
	}

	int32 FirstCount = 0;
	int32 SecondCount = 0;
	int32 MoveCount = 0;
	FVector2D LastMove = FVector2D::ZeroVector;
};
