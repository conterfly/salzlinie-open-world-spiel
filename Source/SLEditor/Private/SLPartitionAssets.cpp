#include "SLPartitionAssets.h"

#include "SLAssetWriter.h"
#include "SLLog.h"
#include "SLStreamingSettings.h"
#include "UObject/UnrealType.h"
#include "WorldPartition/DataLayer/DataLayerAsset.h"
#include "WorldPartition/HLOD/HLODBuilder.h"
#include "WorldPartition/HLOD/HLODLayer.h"

namespace
{
	/** Nah: dieselben Meshes als Instanzen. Mittel: ein Mesh je Zelle. Fern: eine grobe Hülle je Zelle. */
	constexpr EHLODLayerType ModelTypes[] = { EHLODLayerType::Instancing, EHLODLayerType::MeshMerge, EHLODLayerType::MeshApproximate };

	/**
	 * Setzt einen Schalter in verschachtelten Einstellungen, z. B. { MeshMergeSettings, MaterialSettings, bEmissiveMap }.
	 * Über Namen, weil die Klassen der Einstellungen in einem Editor-Plugin liegen. [PRÜFEN: Namen in 5.9]
	 */
	bool EnableSwitch(UObject& Object, std::initializer_list<const TCHAR*> Path)
	{
		const UStruct* Struct = Object.GetClass();
		void* Container = &Object;
		const int32 LastIndex = static_cast<int32>(Path.size()) - 1;
		for (int32 Index = 0; Index <= LastIndex; ++Index)
		{
			const FProperty* const Property = Struct->FindPropertyByName(FName(Path.begin()[Index]));
			if (Index == LastIndex)
			{
				if (const FBoolProperty* const Switch = CastField<FBoolProperty>(Property))
				{
					Switch->SetPropertyValue_InContainer(Container, true);
					return true;
				}
			}
			else if (const FStructProperty* const Inner = CastField<FStructProperty>(Property))
			{
				Container = Inner->ContainerPtrToValuePtr<void>(Container);
				Struct = Inner->Struct;
				continue;
			}
			UE_LOG(LogSLEditor, Error, TEXT("%s kennt die Einstellung %s nicht"), *Object.GetClass()->GetName(), Path.begin()[Index]);
			return false;
		}
		return false;
	}

	/** Leuchtende Fenster und Schilder müssen ins Fernmodell, sonst ist die Stadt nachts aus der Ferne dunkel (Modul 022). */
	bool PrepareForNight(UHLODLayer& Layer)
	{
		// Die Engine legt die Einstellungen const an, sie gehören aber diesem Asset.
		UHLODBuilderSettings* const Settings = const_cast<UHLODBuilderSettings*>(Layer.GetHLODBuilderSettings());
		if (Settings == nullptr)
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s hat keine Einstellungen. Ist das Plugin WorldPartitionHLODUtilities aktiv?"), *Layer.GetName());
			return false;
		}
		switch (Layer.GetLayerType())
		{
		case EHLODLayerType::MeshMerge:
			return EnableSwitch(*Settings, { TEXT("MeshMergeSettings"), TEXT("MaterialSettings"), TEXT("bEmissiveMap") })
				&& EnableSwitch(*Settings, { TEXT("MeshMergeSettings"), TEXT("NaniteSettings"), TEXT("bEnabled") });
		case EHLODLayerType::MeshApproximate:
			return EnableSwitch(*Settings, { TEXT("MeshApproximationSettings"), TEXT("MaterialSettings"), TEXT("bEmissiveMap") })
				&& EnableSwitch(*Settings, { TEXT("MeshApproximationSettings"), TEXT("bGenerateNaniteEnabledMesh") });
		default:
			// Instanzen behalten ihre eigenen Materialien und leuchten von selbst.
			return true;
		}
	}

	bool FillDistanceModel(UHLODLayer& Layer, EHLODLayerType Type, UHLODLayer* Next)
	{
		Layer.SetLayerType(Type);
		Layer.SetParentLayer(Next);
		// Wie nach einer Auswahl von Hand: Erst dieser Aufruf legt die passenden Einstellungen an.
		FPropertyChangedEvent Event(UHLODLayer::StaticClass()->FindPropertyByName(UHLODLayer::GetLayerTypePropertyName()));
		static_cast<UObject&>(Layer).PostEditChangeProperty(Event);
		return PrepareForNight(Layer);
	}
}

TConstArrayView<const TCHAR*> FSLPartitionAssets::GetDataLayerNames()
{
	static const TCHAR* const Names[] = { TEXT("DL_Night"), TEXT("DL_Region_PortHalden") };
	return Names;
}

bool FSLPartitionAssets::Build(FObjectSource Source)
{
	bool bIsNew = false;
	const USLStreamingSettings* const Settings = Cast<USLStreamingSettings>(Source(USLStreamingSettings::StaticClass(), TEXT("DA_StreamingSettings"), bIsNew));
	if (Settings == nullptr)
	{
		return false;
	}
	if (Settings->DistanceModels.Num() != UE_ARRAY_COUNT(ModelTypes))
	{
		UE_LOG(LogSLEditor, Error, TEXT("DA_StreamingSettings braucht genau %d Fernmodelle"), static_cast<int32>(UE_ARRAY_COUNT(ModelTypes)));
		return false;
	}

	// Von fern nach nah, denn jede Stufe verweist auf die nächste.
	UHLODLayer* Next = nullptr;
	for (int32 Index = Settings->DistanceModels.Num() - 1; Index >= 0; --Index)
	{
		UHLODLayer* const Layer = Cast<UHLODLayer>(Source(UHLODLayer::StaticClass(), Settings->DistanceModels[Index].LayerName.ToString(), bIsNew));
		if (Layer == nullptr || (bIsNew && !FillDistanceModel(*Layer, ModelTypes[Index], Next)))
		{
			return false;
		}
		Next = Layer;
	}

	for (const TCHAR* const Name : GetDataLayerNames())
	{
		UDataLayerAsset* const Layer = Cast<UDataLayerAsset>(Source(UDataLayerAsset::StaticClass(), Name, bIsNew));
		if (Layer == nullptr)
		{
			return false;
		}
		if (bIsNew)
		{
			// Im Spiel schaltbar, nicht nur im Editor.
			Layer->SetType(EDataLayerType::Runtime);
		}
	}
	return true;
}

const USLStreamingSettings* FSLPartitionAssets::LoadSettings()
{
	return Cast<USLStreamingSettings>(FSLAssetWriter::Load(GetFolder() / TEXT("DA_StreamingSettings"), USLStreamingSettings::StaticClass()));
}

TArray<UHLODLayer*> FSLPartitionAssets::LoadDistanceModels(const USLStreamingSettings& Settings)
{
	TArray<UHLODLayer*> Layers;
	for (const FSLDistanceModel& Model : Settings.DistanceModels)
	{
		UHLODLayer* const Layer = Cast<UHLODLayer>(FSLAssetWriter::Load(GetFolder() / Model.LayerName.ToString(), UHLODLayer::StaticClass()));
		if (Layer == nullptr)
		{
			return {};
		}
		Layers.Add(Layer);
	}
	return Layers;
}

TArray<UDataLayerAsset*> FSLPartitionAssets::LoadDataLayers()
{
	TArray<UDataLayerAsset*> Layers;
	for (const TCHAR* const Name : GetDataLayerNames())
	{
		UDataLayerAsset* const Layer = Cast<UDataLayerAsset>(FSLAssetWriter::Load(GetFolder() / Name, UDataLayerAsset::StaticClass()));
		if (Layer == nullptr)
		{
			return {};
		}
		Layers.Add(Layer);
	}
	return Layers;
}
