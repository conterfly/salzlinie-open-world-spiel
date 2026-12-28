#include "SLPerfGateFiles.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Perf/SLPerfBudgets.h"
#include "SLMeasureFile.h"

FSLPerfGateFiles::FSLPerfGateFiles(const FString& InFolder)
	: Folder(InFolder)
{
	// Alte Läufe würden sonst mitgewertet.
	IFileManager::Get().DeleteDirectory(*Folder, /*RequireExists*/ false, /*Tree*/ true);
	bReady = FFileHelper::SaveStringArrayToFile(GetBudgetLines(*USLPerfBudgets::Load()), *(Folder / TEXT("Budgets.csv")), FFileHelper::EEncodingOptions::ForceUTF8);
}

bool FSLPerfGateFiles::AddRun(const FString& ProfileFile)
{
	++RunCount;
	return IFileManager::Get().Copy(*(Folder / FString::Printf(TEXT("Lauf%d.csv"), RunCount)), *ProfileFile) == COPY_OK;
}

TArray<FString> FSLPerfGateFiles::GetBudgetLines(const USLPerfBudgets& Budgets)
{
	TArray<FString> Lines;
	const auto Add = [&Lines](const TCHAR* Area, const FString& Category, float Value)
	{
		Lines.Add(FString::Printf(TEXT("%s;%s;%s"), Area, *Category, *FSLMeasureFile::ToCsvNumber(Value)));
	};
	Lines.Add(TEXT("Bereich;Kategorie;Grenze ms"));
	Add(TEXT("Bild"), TEXT("Mittel"), Budgets.FrameMs);
	Add(TEXT("Bild"), TEXT("Perzentil99"), Budgets.Percentile99Ms);
	Add(TEXT("Toleranz"), TEXT("Prozent"), Budgets.TolerancePct);
	for (int32 Index = 0; Index < static_cast<int32>(ESLPerfCategory::Count); ++Index)
	{
		const ESLPerfCategory Category = static_cast<ESLPerfCategory>(Index);
		Add(TEXT("CPU"), USLPerfBudgets::GetCategoryName(Category), Budgets.GetCpuMs(Category));
	}
	// Dieselben Namen stehen in Tools/PerfGate.py bei GPU_WORDS.
	Add(TEXT("GPU"), TEXT("Geometrie"), Budgets.GeometryMs);
	Add(TEXT("GPU"), TEXT("Lumen"), Budgets.LumenMs);
	Add(TEXT("GPU"), TEXT("Schatten"), Budgets.ShadowMs);
	Add(TEXT("GPU"), TEXT("Materialien"), Budgets.MaterialMs);
	Add(TEXT("GPU"), TEXT("Volumetrik"), Budgets.VolumetricMs);
	Add(TEXT("GPU"), TEXT("Haare"), Budgets.HairMs);
	Add(TEXT("GPU"), TEXT("Post und TSR"), Budgets.PostMs);
	return Lines;
}
