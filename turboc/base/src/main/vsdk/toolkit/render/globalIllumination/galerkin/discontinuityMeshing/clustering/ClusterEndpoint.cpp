#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterEndpoint.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

ClusterEndpoint::ClusterEndpoint(): cluster(NULL), triangle(NULL) {}
ClusterEndpoint::ClusterEndpoint(ClusterNode *value): cluster(value), triangle(NULL) {}
ClusterEndpoint::ClusterEndpoint(TriangleElement *value): cluster(NULL), triangle(value) {}
ClusterNode *ClusterEndpoint::getCluster() const { return cluster; }
TriangleElement *ClusterEndpoint::getTriangle() const { return triangle; }
int ClusterEndpoint::getFirstFace() const {
    return cluster != NULL ? cluster->getFirstFace() : triangle->getMesh()->getFaceIndex();
}
int ClusterEndpoint::getLastFace() const {
    return cluster != NULL ? cluster->getLastFace() : triangle->getMesh()->getFaceIndex();
}
int ClusterEndpoint::getNumberOfChildren() const {
    if ( triangle != NULL ) return triangle->getNumberOfChildren();
    if ( cluster->getMesh() != NULL ) return cluster->getMesh()->getNumberOfRoots();
    return cluster->getNumberOfChildren();
}
ClusterEndpoint ClusterEndpoint::getChild(int index) const {
    if ( triangle != NULL ) return ClusterEndpoint(triangle->getChild(index));
    if ( cluster->getMesh() != NULL ) return ClusterEndpoint(cluster->getMesh()->getRoot(index));
    return ClusterEndpoint(cluster->getChild(index));
}
