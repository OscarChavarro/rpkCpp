#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.h"

BinnedSahTraversalWorkspace::BinnedSahTraversalWorkspace() : statisticsRef(0)
{
    // The stacks are written before they are read: nothing to clear.
}

BinnedSahTraversalWorkspace::BinnedSahTraversalWorkspace(RaytraceCounters *inStatisticsRef) :
    statisticsRef(inStatisticsRef)
{
}

RaytraceCounters *
BinnedSahTraversalWorkspace::getStatistics() const
{
    return statisticsRef;
}

int *
BinnedSahTraversalWorkspace::getNodeStack(int level)
{
    return nodeStacks[level];
}

double *
BinnedSahTraversalWorkspace::getDistanceStack(int level)
{
    return distanceStacks[level];
}
