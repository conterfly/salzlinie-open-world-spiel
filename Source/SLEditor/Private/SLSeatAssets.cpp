#include "SLSeatAssets.h"

#include "SLSeatLayout.h"

bool FSLSeatAssets::Build(FObjectSource Source)
{
	// Die Standardwerte der Klasse sind die Referenz-Limousine. Die Montagen trägt später die Handarbeit ein.
	bool bIsNew = false;
	return Source(USLSeatLayout::StaticClass(), TEXT("DA_SeatLayout_Sedan"), bIsNew) != nullptr;
}
