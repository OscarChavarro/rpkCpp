#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree.h"

SpatialGroupTree::SpatialGroupTree(const ArrayList<double> &inPrimitiveBoxes, const double *rootBoxRef) :
    primitiveBoxes(inPrimitiveBoxes),
    groupBoxes(),
    groupBounded(),
    groupParent(),
    groupMembers(),
    groupPrimitiveCount(),
    primitiveGrouped(),
    numberOfPrimitives((int)(inPrimitiveBoxes.size() / 6))
{
    for ( int i = 0; i < numberOfPrimitives; i++ ) {
        primitiveGrouped.add(0);
    }
    newGroup(-1, rootBoxRef);
}

SpatialGroupTree::~SpatialGroupTree()
{
    for ( long int i = 0; i < groupMembers.size(); i++ ) {
        delete groupMembers.get(i);
    }
}

int
SpatialGroupTree::newGroup(const int parent, const double *boxRef)
{
    const int group = (int)groupParent.size();
    for ( int k = 0; k < 6; k++ ) {
        groupBoxes.add(boxRef != NULL ? boxRef[k] : 0.0);
    }
    groupBounded.add(boxRef != NULL ? 1 : 0);
    groupParent.add(parent);
    groupMembers.add(new ArrayList<int>());
    groupPrimitiveCount.add(0);
    return group;
}

int
SpatialGroupTree::addGroup(const int parent, const double *boxRef)
{
    if ( parent < 0 || parent >= getNumberOfGroups() ) {
        return -1;
    }
    const int group = newGroup(parent, boxRef);
    groupMembers.get(parent)->add(-group - 1);
    return group;
}

BOOLEAN
SpatialGroupTree::addPrimitive(const int group, const int primitive)
{
    if ( group < 0 || group >= getNumberOfGroups()
      || primitive < 0 || primitive >= numberOfPrimitives
      || primitiveGrouped.get(primitive) != 0 ) {
        return FALSE;
    }
    primitiveGrouped.get(primitive) = 1;
    groupMembers.get(group)->add(primitive);
    for ( int g = group; g >= 0; g = groupParent.get(g) ) {
        groupPrimitiveCount.get(g)++;
    }
    return TRUE;
}

int
SpatialGroupTree::getNumberOfPrimitives() const
{
    return numberOfPrimitives;
}

int
SpatialGroupTree::getNumberOfGroups() const
{
    return (int)groupParent.size();
}

const ArrayList<double> &
SpatialGroupTree::getPrimitiveBoxes() const
{
    return primitiveBoxes;
}

BOOLEAN
SpatialGroupTree::isBounded(const int group) const
{
    return groupBounded.get(group) != 0;
}

double
SpatialGroupTree::getGroupBox(const int group, const int coordinate) const
{
    return groupBoxes.get(6 * group + coordinate);
}

int
SpatialGroupTree::getParent(const int group) const
{
    return groupParent.get(group);
}

int
SpatialGroupTree::getNumberOfMembers(const int group) const
{
    return (int)groupMembers.get(group)->size();
}

int
SpatialGroupTree::getMember(const int group, const int i) const
{
    return (*groupMembers.get(group)).get(i);
}

int
SpatialGroupTree::getPrimitiveCount(const int group) const
{
    return groupPrimitiveCount.get(group);
}
