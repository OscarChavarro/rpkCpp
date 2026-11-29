#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTraversalWorkspace.h"

GridTraversalWorkspace::GridTraversalWorkspace() :
    // No mailbox: nothing grows with the mesh (see GridTriangleHierarchy)
    indexWorkspace(0)
{
}

SpatialIndexWorkspace &
GridTraversalWorkspace::getIndexWorkspace()
{
    return indexWorkspace;
}
