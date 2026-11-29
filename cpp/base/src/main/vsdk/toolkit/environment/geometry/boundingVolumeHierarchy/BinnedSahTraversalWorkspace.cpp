#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.h"

BinnedSahTraversalWorkspace::BinnedSahTraversalWorkspace(RaytraceCounters *inStatistics) :
    statistics(inStatistics)
{
    // The stacks are written before they are read: nothing to clear.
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

RaytraceCounters *
BinnedSahTraversalWorkspace::getStatistics() const
{
    return statistics;
}
