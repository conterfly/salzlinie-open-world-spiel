// Legt die Inhalte von Modul 010 an: DA_StreamingSettings, drei Stufen Fernmodelle HL_* und die Data Layer DL_*.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class UDataLayerAsset;
class UHLODLayer;
class USLStreamingSettings;

struct SLEDITOR_API FSLPartitionAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/World/010_World-Partition"); }

	/** DL_Night und je Region ein DL_Region_<Name>. Missionen legen ihre DL_Mission_* selbst an (Modul 085). */
	static TConstArrayView<const TCHAR*> GetDataLayerNames();

	/** false mit Log-Fehler, wenn ein Asset nicht lesbar ist oder die Engine eine Einstellung nicht kennt. */
	static bool Build(FObjectSource Source);

	/** nullptr mit Log-Fehler, wenn das Asset fehlt. */
	static const USLStreamingSettings* LoadSettings();

	/** Stufen aus DA_StreamingSettings, von nah nach fern. Leer mit Log-Fehler, wenn eine fehlt. */
	static TArray<UHLODLayer*> LoadDistanceModels(const USLStreamingSettings& Settings);

	/** Leer mit Log-Fehler, wenn einer fehlt. */
	static TArray<UDataLayerAsset*> LoadDataLayers();
};
