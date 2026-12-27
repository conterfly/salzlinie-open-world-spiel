#include "SLVehicleExchange.h"

#include "Misc/ScopeLock.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

void FSLVehicleExchange::SetOrders(const FSLVehicleOrders& NewOrders)
{
	const FScopeLock Guard(&Lock);
	Orders = NewOrders;
}

FSLVehicleOrders FSLVehicleExchange::GetOrders() const
{
	const FScopeLock Guard(&Lock);
	return Orders;
}

void FSLVehicleExchange::SetReadout(const FSLVehicleReadout& NewReadout)
{
	const FScopeLock Guard(&Lock);
	Readout = NewReadout;
}

FSLVehicleReadout FSLVehicleExchange::GetReadout() const
{
	const FScopeLock Guard(&Lock);
	return Readout;
}
