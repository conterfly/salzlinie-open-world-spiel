// Zeigt den Untergrund als Farbfelder rund um den Spieler. Einschalten: sl.Surface.Debug 1

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"

#include "SLSurfaceDebugSubsystem.generated.h"

/** Tick ist nötig, weil die Felder jeden Frame neu gezeichnet werden. Er läuft nur bei eingeschalteter Anzeige. */
UCLASS()
class USLSurfaceDebugSubsystem final : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
};
