#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterEndpoint.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

ClusterEndpoint::ClusterEndpoint(): clusterRef(NULL), triangleRef(NULL) {}
ClusterEndpoint::ClusterEndpoint(ClusterNode *valueRef): clusterRef(valueRef), triangleRef(NULL) {}
ClusterEndpoint::ClusterEndpoint(TriangleElement *valueRef): clusterRef(NULL), triangleRef(valueRef) {}
ClusterNode *ClusterEndpoint::getCluster() const { return clusterRef; }
TriangleElement *ClusterEndpoint::getTriangle() const { return triangleRef; }
int ClusterEndpoint::getFirstFace() const {
    return clusterRef != NULL ? clusterRef->getFirstFace() : triangleRef->getMesh()->getFaceIndex();
}
int ClusterEndpoint::getLastFace() const {
    return clusterRef != NULL ? clusterRef->getLastFace() : triangleRef->getMesh()->getFaceIndex();
}
int ClusterEndpoint::getNumberOfChildren() const {
    if ( triangleRef != NULL ) return triangleRef->getNumberOfChildren();
    if ( clusterRef->getMesh() != NULL ) return clusterRef->getMesh()->getNumberOfRoots();
    return clusterRef->getNumberOfChildren();
}
ClusterEndpoint ClusterEndpoint::getChild(int index) const {
    if ( triangleRef != NULL ) return ClusterEndpoint(triangleRef->getChild(index));
    if ( clusterRef->getMesh() != NULL ) return ClusterEndpoint(clusterRef->getMesh()->getRoot(index));
    return ClusterEndpoint(clusterRef->getChild(index));
}
