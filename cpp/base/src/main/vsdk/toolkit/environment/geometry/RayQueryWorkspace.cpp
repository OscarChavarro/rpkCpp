#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"

RayQueryWorkspace::RayQueryWorkspace() : statistics(), binnedSah(&statistics)
{
}

RayQueryWorkspace::RayQueryWorkspace(const RayQueryWorkspace &) :
    statistics(), binnedSah(&statistics)
{
}

RayQueryWorkspace &
RayQueryWorkspace::operator=(const RayQueryWorkspace &)
{
    return *this;
}

BinnedSahTraversalWorkspace &
RayQueryWorkspace::getBinnedSah()
{
    return binnedSah;
}

GridTraversalWorkspace &
RayQueryWorkspace::getGrid()
{
    return grid;
}

RaytraceCounters &
RayQueryWorkspace::getStatistics()
{
    return statistics;
}
