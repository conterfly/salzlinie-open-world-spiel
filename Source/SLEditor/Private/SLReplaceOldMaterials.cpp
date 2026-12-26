// Konsolenbefehl sl.Material.ReplaceOld für Projekte, in denen CreateAssets schon vor Modul 025 gelaufen ist. Löscht nichts.

#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "LandscapeProxy.h"
#include "Materials/MaterialInstanceConstant.h"
#include "ScopedTransaction.h"
#include "SLAssetWriter.h"
#include "SLBuildingAssets.h"
#include "SLLog.h"
#include "SLMaterialAssets.h"

namespace
{
	/** Zahl der Landscapes, die ein neues Material bekommen haben. */
	int32 ReplaceLandscapeMaterial(UWorld& World, UMaterialInterface& Material)
	{
		int32 Count = 0;
		const FScopedTransaction Transaction(NSLOCTEXT("SLEditor", "ReplaceMaterial", "Gel\u00E4ndematerial ersetzen"));
		for (TActorIterator<ALandscapeProxy> It(&World); It; ++It)
		{
			if (It->LandscapeMaterial != &Material)
			{
				It->Modify();
				It->LandscapeMaterial = &Material;
				It->PostEditChange();
				++Count;
			}
		}
		return Count;
	}

	void RunReplace(UWorld* World)
	{
		if (World == nullptr || World->WorldType != EWorldType::Editor)
		{
			UE_LOG(LogSLEditor, Error, TEXT("Nur im Editor und bei beendetem Spieltest moeglich"));
			return;
		}
		UMaterialInterface* const Ground = FSLMaterialAssets::LoadLandscapeMaterial();
		TArray<UMaterialInstanceConstant*> Changed;
		if (Ground == nullptr || !FSLBuildingAssets::RefillMaterials(Changed))
		{
			UE_LOG(LogSLEditor, Error, TEXT("Materialien nicht ersetzt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
			return;
		}
		int32 SavedCount = 0;
		for (UMaterialInstanceConstant* const Instance : Changed)
		{
			SavedCount += FSLAssetWriter::Save(*Instance) ? 1 : 0;
		}
		const int32 LandscapeCount = ReplaceLandscapeMaterial(*World, *Ground);
		UE_LOG(LogSLEditor, Display, TEXT("%d von %d alten Instanzen umgestellt, %d Landscapes mit neuem Material. Jetzt File > Save All"), SavedCount, Changed.Num(), LandscapeCount);
	}

	const FAutoConsoleCommandWithWorld ReplaceCommand(
		TEXT("sl.Material.ReplaceOld"),
		TEXT("Stellt Gebaeude und Gelaende aus der Zeit vor Modul 025 auf die Mastermaterialien um"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunReplace));
}
