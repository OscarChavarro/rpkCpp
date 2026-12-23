#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"

GalerkinGeometryTable::GalerkinGeometryTable():
    kind(),
    bounded(),
    bounds(),
    firstFace(),
    lastFace(),
    firstItem(),
    numberOfItems(),
    items(),
    clusterWorld(),
    sceneWorld(),
    clusterRoot(-1)
{
}

GalerkinGeometryTable::~GalerkinGeometryTable() {
}

int
GalerkinGeometryTable::addNode(
    const GalerkinGeometryNodeKind inKind,
    const BOOLEAN inBounded,
    const AxisAlignedBoundingBox &inBounds,
    const int inFirstFace,
    const int inLastFace)
{
    const int node = ((int)(kind.size()));
    kind.add(inKind);
    bounded.add(inBounded ? 1 : 0);
    bounds.add(inBounds);
    firstFace.add(inFirstFace);
    lastFace.add(inLastFace);
    firstItem.add(((int)(items.size())));
    numberOfItems.add(0);
    return node;
}

void
GalerkinGeometryTable::setItems(const int node, const ArrayList<int> &nodeItems) {
    if ( numberOfItems.get(node) != 0 ) {
        Logger::reportMessage("GalerkinGeometryTable", Logger::FATAL_ERROR, "setItems", "The items of a node are set once");
    }
    firstItem.set(node, ((int)(items.size())));
    numberOfItems.set(node, ((int)(nodeItems.size())));
    for ( int i = 0; i < nodeItems.size(); i++ ) {
        items.add(nodeItems.get(i));
    }
}

/**
Sets the root of the cluster hierarchy; its top-level nodes are the children
of the root, or the root itself when it is a primitive
*/
void
GalerkinGeometryTable::setClusterRoot(const int node) {
    clusterRoot = node;
    clusterWorld.clear();
    if ( node < 0 ) {
        return;
    }
    if ( isAggregate(node) ) {
        for ( int i = 0; i < getNumberOfItems(node); i++ ) {
            clusterWorld.add(getItem(node, i));
        }
    } else {
        clusterWorld.add(node);
    }
}

void
GalerkinGeometryTable::addToSceneWorld(const int node) {
    sceneWorld.add(node);
}

void
GalerkinGeometryTable::clear() {
    kind.clear();
    bounded.clear();
    bounds.clear();
    firstFace.clear();
    lastFace.clear();
    firstItem.clear();
    numberOfItems.clear();
    items.clear();
    clusterWorld.clear();
    sceneWorld.clear();
    clusterRoot = -1;
}

int
GalerkinGeometryTable::getNumberOfNodes() const {
    return ((int)(kind.size()));
}

GalerkinGeometryNodeKind
GalerkinGeometryTable::getKind(const int node) const {
    return kind.get(node);
}

BOOLEAN
GalerkinGeometryTable::isAggregate(const int node) const {
    return kind.get(node) == GalerkinGeometryNodeKind::AGGREGATE;
}

BOOLEAN
GalerkinGeometryTable::isBounded(const int node) const {
    return bounded.get(node) != 0;
}

const AxisAlignedBoundingBox &
GalerkinGeometryTable::getBounds(const int node) const {
    return bounds.get(node);
}

int
GalerkinGeometryTable::getFirstFace(const int node) const {
    return firstFace.get(node);
}

int
GalerkinGeometryTable::getLastFace(const int node) const {
    return lastFace.get(node);
}

int
GalerkinGeometryTable::getNumberOfItems(const int node) const {
    return numberOfItems.get(node);
}

int
GalerkinGeometryTable::getItem(const int node, const int k) const {
    return items.get(firstItem.get(node) + k);
}

int
GalerkinGeometryTable::getClusterRoot() const {
    return clusterRoot;
}

const ArrayList<int> &
GalerkinGeometryTable::getClusterWorld() const {
    return clusterWorld;
}

const ArrayList<int> &
GalerkinGeometryTable::getSceneWorld() const {
    return sceneWorld;
}
