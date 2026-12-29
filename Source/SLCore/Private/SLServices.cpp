#include "SLServices.h"

#include "Engine/GameInstance.h"
#include "Null/SLNullCameraDirector.h"
#include "Null/SLNullCrowdQuery.h"
#include "Null/SLNullDamageable.h"
#include "Null/SLNullDialogue.h"
#include "Null/SLNullDispatch.h"
#include "Null/SLNullEffects.h"
#include "Null/SLNullGroundTracks.h"
#include "Null/SLNullInteractable.h"
#include "Null/SLNullInventory.h"
#include "Null/SLNullMission.h"
#include "Null/SLNullNpcMemory.h"
#include "Null/SLNullNightLights.h"
#include "Null/SLNullPlantTouch.h"
#include "Null/SLNullPricing.h"
#include "Null/SLNullRoadGraph.h"
#include "Null/SLNullSaveable.h"
#include "Null/SLNullStreaming.h"
#include "Null/SLNullSurfaceQuery.h"
#include "Null/SLNullVehicleSim.h"
#include "Null/SLNullWallet.h"
#include "Null/SLNullWanted.h"
#include "Null/SLNullWaterQuery.h"
#include "Null/SLNullWeather.h"
#include "Null/SLNullWorldClock.h"
#include "SLGameInstanceLookup.h"
#include "SLLog.h"

namespace
{
	/** Trägt das Standardobjekt der Null-Klasse ein. Es lebt so lange wie das Programm und ist zustandslos. */
	template <typename InterfaceType, typename NullClass>
	void AddNull(TMap<const UClass*, void*>& Nulls)
	{
		InterfaceType* const Address = GetMutableDefault<NullClass>();
		Nulls.Add(InterfaceType::UClassType::StaticClass(), Address);
	}

	TMap<const UClass*, void*> MakeNulls()
	{
		TMap<const UClass*, void*> Nulls;
		AddNull<ISLWorldClock, USLNullWorldClock>(Nulls);
		AddNull<ISLSaveable, USLNullSaveable>(Nulls);
		AddNull<ISLSurfaceQuery, USLNullSurfaceQuery>(Nulls);
		AddNull<ISLGroundTracks, USLNullGroundTracks>(Nulls);
		AddNull<ISLEffects, USLNullEffects>(Nulls);
		AddNull<ISLPlantTouch, USLNullPlantTouch>(Nulls);
		AddNull<ISLNightLights, USLNullNightLights>(Nulls);
		AddNull<ISLWaterQuery, USLNullWaterQuery>(Nulls);
		AddNull<ISLStreaming, USLNullStreaming>(Nulls);
		AddNull<ISLRoadGraph, USLNullRoadGraph>(Nulls);
		AddNull<ISLWeather, USLNullWeather>(Nulls);
		AddNull<ISLCameraDirector, USLNullCameraDirector>(Nulls);
		AddNull<ISLInteractable, USLNullInteractable>(Nulls);
		AddNull<ISLVehicleSim, USLNullVehicleSim>(Nulls);
		AddNull<ISLDamageable, USLNullDamageable>(Nulls);
		AddNull<ISLCrowdQuery, USLNullCrowdQuery>(Nulls);
		AddNull<ISLNpcMemory, USLNullNpcMemory>(Nulls);
		AddNull<ISLDispatch, USLNullDispatch>(Nulls);
		AddNull<ISLWanted, USLNullWanted>(Nulls);
		AddNull<ISLInventory, USLNullInventory>(Nulls);
		AddNull<ISLWallet, USLNullWallet>(Nulls);
		AddNull<ISLPricing, USLNullPricing>(Nulls);
		AddNull<ISLMission, USLNullMission>(Nulls);
		AddNull<ISLDialogue, USLNullDialogue>(Nulls);
		return Nulls;
	}
}

void USLServices::Deinitialize()
{
	Providers.Reset();
	Wrappers.Reset();
	Super::Deinitialize();
}

USLServices* USLServices::Get(const UObject* WorldContext)
{
	const UGameInstance* const GameInstance = SLCore::FindGameInstance(WorldContext);
	return GameInstance ? GameInstance->GetSubsystem<USLServices>() : nullptr;
}

void* USLServices::FindNull(const UClass* InterfaceClass)
{
	static const TMap<const UClass*, void*> Nulls = MakeNulls();

	void* const* const Address = Nulls.Find(InterfaceClass);
	ensureMsgf(Address, TEXT("Null-Implementierung fehlt: %s"), *GetNameSafe(InterfaceClass));
	return Address ? *Address : nullptr;
}

void* USLServices::FindEntry(const FProviderMap& Entries, const UClass* InterfaceClass)
{
	const FProvider* const Provider = Entries.Find(InterfaceClass);
	return Provider && Provider->Object.IsValid() ? Provider->Address : nullptr;
}

void* USLServices::FindProviderAddress(const UClass* InterfaceClass) const
{
	return FindEntry(Providers, InterfaceClass);
}

void* USLServices::FindAddress(const UClass* InterfaceClass) const
{
	if (void* const Wrapper = FindEntry(Wrappers, InterfaceClass))
	{
		return Wrapper;
	}
	void* const Address = FindProviderAddress(InterfaceClass);
	return Address ? Address : FindNull(InterfaceClass);
}

bool USLServices::AddEntry(FProviderMap& Entries, UClass* InterfaceClass, UObject* Provider)
{
	void* const Address = Provider ? Provider->GetInterfaceAddress(InterfaceClass) : nullptr;
	if (!ensureMsgf(Address, TEXT("%s implementiert %s nicht in C++"), *GetNameSafe(Provider), *GetNameSafe(InterfaceClass)))
	{
		return false;
	}

	FProvider& Entry = Entries.FindOrAdd(InterfaceClass);
	const UObject* const Current = Entry.Object.Get();
	if (!ensureMsgf(Current == nullptr || Current == Provider, TEXT("%s ist schon durch %s belegt, %s wird abgelehnt"),
		*GetNameSafe(InterfaceClass), *GetNameSafe(Current), *GetNameSafe(Provider)))
	{
		return false;
	}

	Entry.Object = Provider;
	Entry.Address = Address;
	UE_LOG(LogSLCore, Verbose, TEXT("Dienst %s: %s angemeldet"), *GetNameSafe(InterfaceClass), *GetNameSafe(Provider));
	return true;
}

void USLServices::RemoveEntry(FProviderMap& Entries, const UClass* InterfaceClass, const UObject* Provider)
{
	const FProvider* const Entry = Entries.Find(InterfaceClass);
	if (Entry && Entry->Object.Get() == Provider)
	{
		Entries.Remove(InterfaceClass);
		UE_LOG(LogSLCore, Verbose, TEXT("Dienst %s: %s abgemeldet"), *GetNameSafe(InterfaceClass), *GetNameSafe(Provider));
	}
}

void USLServices::UnregisterAll()
{
	Providers.Reset();
	Wrappers.Reset();
}
