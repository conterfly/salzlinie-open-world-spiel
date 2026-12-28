#include "Save/SLSaveMigration.h"

#include "Save/SLSaveData.h"
#include "SLLog.h"

void USLSaveMigration::AddProjectSteps()
{
	// Es gibt bisher nur Fassung 1. Der erste Schritt kommt hierher, sobald sich das Format ändert.
}

ESLSaveResult USLSaveMigration::Run(FSLSaveData& Data) const
{
	const int32 Current = GetCurrentVersion();
	int32& Version = Data.Header.Version;
	if (Version > Current)
	{
		UE_LOG(LogSLCore, Error, TEXT("Spielstand hat Fassung %d, dieses Spiel kennt nur bis %d"), Version, Current);
		return ESLSaveResult::TooNew;
	}
	if (Version < FirstVersion || Version < Current - MaxAge)
	{
		UE_LOG(LogSLCore, Error, TEXT("Spielstand hat Fassung %d, lesbar sind %d bis %d"), Version, FMath::Max(FirstVersion, Current - MaxAge), Current);
		return ESLSaveResult::TooOld;
	}
	for (; Version < Current; ++Version)
	{
		if (!Steps[Version - FirstVersion](Data))
		{
			UE_LOG(LogSLCore, Error, TEXT("Spielstand laesst sich nicht von Fassung %d auf %d heben"), Version, Version + 1);
			return ESLSaveResult::Damaged;
		}
	}
	return ESLSaveResult::Ok;
}
