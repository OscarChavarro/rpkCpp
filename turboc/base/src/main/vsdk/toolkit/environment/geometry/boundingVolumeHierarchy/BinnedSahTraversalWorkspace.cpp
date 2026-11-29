#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.h"

BinnedSahTraversalWorkspace::BinnedSahTraversalWorkspace() : statistics(0)
{
    // The stacks are written before they are read: nothing to clear.
}

BinnedSahTraversalWorkspace::BinnedSahTraversalWorkspace(RaytraceCounters *inStatistics) :
    statistics(inStatistics)
{
}

RaytraceCounters *
BinnedSahTraversalWorkspace::getStatistics() const
{
    return statistics;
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
