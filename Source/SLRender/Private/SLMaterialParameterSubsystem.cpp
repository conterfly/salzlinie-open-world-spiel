#include "SLMaterialParameterSubsystem.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/PackageName.h"
#include "SLLog.h"
#include "SLWind.h"

void USLMaterialParameterSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (!CollectionAsset.IsNull() && FPackageName::DoesPackageExist(CollectionAsset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: winziges Asset, jedes Material der Karte braucht es ohnehin sofort.
		WorldParams = CollectionAsset.LoadSynchronous();
	}
	if (WorldParams == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("MPC_World fehlt (%s), Naesse, Schmutz und Alter bleiben ohne Wirkung. Tools/CreateAssets.ps1 legt es an"), *CollectionAsset.ToString());
	}
}

void USLMaterialParameterSubsystem::SetWorldState(ESLSurfaceState State, float Value01)
{
	if (UMaterialParameterCollectionInstance* const Instance = GetInstance())
	{
		const float Shown01 = FMath::Clamp(Value01, 0.0f, 1.0f);
		Instance->SetScalarParameterValue(GetParameterName(State), Shown01);
		if (State == ESLSurfaceState::Wetness)
		{
			// Von Hand gesetzt gilt die Nässe in der Sonne wie im Schatten.
			Instance->SetVectorParameterValue(SLWorldParams::WetBySun, FLinearColor(Shown01, Shown01, Shown01, Shown01));
		}
	}
}

float USLMaterialParameterSubsystem::GetWorldState(ESLSurfaceState State) const
{
	float Value01 = 0.0f;
	if (const UMaterialParameterCollectionInstance* const Instance = GetInstance())
	{
		Instance->GetScalarParameterValue(GetParameterName(State), Value01);
	}
	return Value01;
}

void USLMaterialParameterSubsystem::SetDrought(float Value01)
{
	if (UMaterialParameterCollectionInstance* const Instance = GetInstance())
	{
		Instance->SetScalarParameterValue(SLWorldParams::Drought, FMath::Clamp(Value01, 0.0f, 1.0f));
	}
}

float USLMaterialParameterSubsystem::GetDrought() const
{
	float Value01 = 0.0f;
	if (const UMaterialParameterCollectionInstance* const Instance = GetInstance())
	{
		Instance->GetScalarParameterValue(SLWorldParams::Drought, Value01);
	}
	return Value01;
}

void USLMaterialParameterSubsystem::SetTimeOfDay(double Hour)
{
	constexpr double HoursPerDay = 24.0;
	if (UMaterialParameterCollectionInstance* const Instance = GetInstance())
	{
		Instance->SetScalarParameterValue(SLWorldParams::TimeOfDayHour, static_cast<float>(Hour - HoursPerDay * FMath::FloorToDouble(Hour / HoursPerDay)));
	}
}

void USLMaterialParameterSubsystem::SetFxClock(double Seconds)
{
	if (UMaterialParameterCollectionInstance* const Instance = GetInstance())
	{
		Instance->SetScalarParameterValue(SLWorldParams::FxClockSec, static_cast<float>(Seconds));
	}
}

void USLMaterialParameterSubsystem::SetWind(const FVector& WindMs)
{
	if (UMaterialParameterCollectionInstance* const Instance = GetInstance())
	{
		Instance->SetVectorParameterValue(SLWorldParams::WindMs, FLinearColor(WindMs));
		Instance->SetScalarParameterValue(SLWorldParams::WindTipCm, static_cast<float>(FSLWind::GetTipCm(WindMs.Size2D())));
	}
}

FVector USLMaterialParameterSubsystem::GetWindMs() const
{
	FLinearColor WindMs(0.0f, 0.0f, 0.0f, 0.0f);
	if (const UMaterialParameterCollectionInstance* const Instance = GetInstance())
	{
		Instance->GetVectorParameterValue(SLWorldParams::WindMs, WindMs);
	}
	return FVector(WindMs);
}

double USLMaterialParameterSubsystem::GetWindTipCm() const
{
	float TipCm = 0.0f;
	if (const UMaterialParameterCollectionInstance* const Instance = GetInstance())
	{
		Instance->GetScalarParameterValue(SLWorldParams::WindTipCm, TipCm);
	}
	return TipCm;
}

void USLMaterialParameterSubsystem::SetObjectState(UPrimitiveComponent& Component, ESLSurfaceState State, float Value01)
{
	if (ensureMsgf(State < ESLSurfaceState::Count, TEXT("Unbekannter Zustand %d"), static_cast<int32>(State)))
	{
		Component.SetCustomPrimitiveDataFloat(static_cast<int32>(State), FMath::Clamp(Value01, 0.0f, 1.0f));
	}
}

void USLMaterialParameterSubsystem::SetOwnWetness(UPrimitiveComponent& Component, float Wet01)
{
	Component.SetCustomPrimitiveDataFloat(static_cast<int32>(ESLSurfaceState::Wetness), OwnWetnessBase + FMath::Clamp(Wet01, 0.0f, 1.0f));
}

const TCHAR* USLMaterialParameterSubsystem::GetParameterName(ESLSurfaceState State)
{
	switch (State)
	{
	case ESLSurfaceState::Wetness:
		return SLWorldParams::Wetness;
	case ESLSurfaceState::Dirt:
		return SLWorldParams::Dirt;
	case ESLSurfaceState::Age:
		return SLWorldParams::Age;
	default:
		ensureMsgf(false, TEXT("Unbekannter Zustand %d"), static_cast<int32>(State));
		return SLWorldParams::Wetness;
	}
}

UMaterialParameterCollectionInstance* USLMaterialParameterSubsystem::GetInstance() const
{
	const UWorld* const World = GetWorld();
	return World != nullptr && WorldParams != nullptr ? World->GetParameterCollectionInstance(WorldParams) : nullptr;
}
