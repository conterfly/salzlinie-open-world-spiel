// Regeln für IDs von Definitionen: Bereich.Name, z. B. Vehicle.Limousine

#pragma once

#include "CoreMinimal.h"

struct SLCORE_API FSLIdRules
{
	static constexpr int32 MaxLength = 64;

	/** So oft darf eine ID umbenannt worden sein. */
	static constexpr int32 MaxRedirects = 5;

	/** Leer, wenn die ID gültig ist, sonst der Grund. */
	static FString FindProblem(FName Id);

	/** true, wenn die ID mit „Bereich.“ beginnt. */
	static bool HasDomain(FName Id, const FString& Domain);

	/** Vehicle.Limousine wird zu DA_Vehicle_Limousine. */
	static FString MakeAssetName(FName Id);
};
