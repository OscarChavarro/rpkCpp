#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterEndpoint.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

ClusterEndpoint::ClusterEndpoint(): cluster(nullptr), triangle(nullptr) {}
ClusterEndpoint::ClusterEndpoint(ClusterNode *value): cluster(value), triangle(nullptr) {}
ClusterEndpoint::ClusterEndpoint(TriangleElement *value): cluster(nullptr), triangle(value) {}
ClusterNode *ClusterEndpoint::getCluster() const { return cluster; }
TriangleElement *ClusterEndpoint::getTriangle() const { return triangle; }
int ClusterEndpoint::getFirstFace() const {
    return cluster != nullptr ? cluster->getFirstFace() : triangle->getMesh()->getPatch()->getFaceIndex();
}
int ClusterEndpoint::getLastFace() const {
    return cluster != nullptr ? cluster->getLastFace() : triangle->getMesh()->getPatch()->getFaceIndex();
}
int ClusterEndpoint::getNumberOfChildren() const {
    if ( triangle != nullptr ) return triangle->getNumberOfChildren();
    if ( cluster->getMesh() != nullptr ) return cluster->getMesh()->getNumberOfRoots();
    return cluster->getNumberOfChildren();
}
ClusterEndpoint ClusterEndpoint::getChild(int index) const {
    if ( triangle != nullptr ) return ClusterEndpoint(triangle->getChild(index));
    if ( cluster->getMesh() != nullptr ) return ClusterEndpoint(cluster->getMesh()->getRoot(index));
    return ClusterEndpoint(cluster->getChild(index));
}
