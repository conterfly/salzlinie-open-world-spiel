#include "SLRoadGraphData.h"

int64 FSLRoadGraphData::GetAllocatedSize() const
{
	int64 Size = Nodes.GetAllocatedSize() + Edges.GetAllocatedSize() + Lanes.GetAllocatedSize() + Turns.GetAllocatedSize()
		+ Points.GetAllocatedSize() + NextLanes.GetAllocatedSize() + YieldLanes.GetAllocatedSize();
	for (const FSLRoadNode& Node : Nodes)
	{
		Size += Node.ArmPhases.GetAllocatedSize();
	}
	return Size;
}
