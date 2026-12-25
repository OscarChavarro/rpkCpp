#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterHierarchy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"

ClusterNode *ClusterHierarchy::buildFaces(int first, int last, const ArrayList<PatchMesh *> &faces) {
    if ( first > last ) return NULL;
    if ( first == last ) return faces.get(first) != NULL ? new ClusterNode(faces.get(first)) : NULL;
    const int middle = first + (last - first) / 2;
    /// OWN: new subtree; ownership passes to the parent node or to the caller.
    ClusterNode *left = buildFaces(first, middle, faces);
    /// OWN: new subtree; ownership passes to the parent node or to the caller.
    ClusterNode *right = buildFaces(middle + 1, last, faces);
    if ( left == NULL ) return right;
    if ( right == NULL ) return left;
    /// OWN: returned to the caller.
    ClusterNode *node = new ClusterNode();
    node->addChild(left);
    node->addChild(right);
    return node;
}

ClusterNode *ClusterHierarchy::buildGeometry(
    const GalerkinGeometryTable *geometriesRef, int node, const ArrayList<PatchMesh *> &faces)
{
    if ( geometriesRef == NULL || node < 0 || geometriesRef->getFirstFace(node) > geometriesRef->getLastFace(node) ) {
        return NULL;
    }
    if ( !geometriesRef->isAggregate(node) ) {
        return buildFaces(geometriesRef->getFirstFace(node), geometriesRef->getLastFace(node), faces);
    }
    /// OWN: deleted in this function, returned to the caller.
    ClusterNode *cluster = new ClusterNode();
    for ( int i = 0; i < geometriesRef->getNumberOfItems(node); i++ ) {
        /// OWN: handed to list `children`.
        ClusterNode *child = buildGeometry(geometriesRef, geometriesRef->getItem(node, i), faces);
        if ( child != NULL ) cluster->addChild(child);
    }
    if ( cluster->getNumberOfChildren() == 0 ) {
        delete cluster;
        return NULL;
    }
    return cluster;
}

void ClusterHierarchy::assignIds(ClusterNode *nodeRef) {
    nodeRef->setId(numberOfClusters++);
    if ( nodeRef->getMesh() != NULL ) {
        patchNodes.set(nodeRef->getFirstFace(), nodeRef);
        nodeRef->getMesh()->setClusterNode(nodeRef);
    }
    for ( int i = 0; i < nodeRef->getNumberOfChildren(); i++ ) assignIds(nodeRef->getChild(i));
}

ClusterHierarchy::ClusterHierarchy(
    const GalerkinGeometryTable *geometriesRef, int rootNode, const ArrayList<PatchMesh *> &faces):
    root(buildGeometry(geometriesRef, rootNode, faces)), numberOfClusters(0), patchNodes()
{
    for ( int i = 0; i < faces.size(); i++ ) patchNodes.add(NULL);
    if ( root != NULL ) {
        root->finish();
        assignIds(root);
        root->updateRadiance();
    }
}

ClusterHierarchy::~ClusterHierarchy() { delete root; }
ClusterNode *ClusterHierarchy::getRoot() const { return root; }
int ClusterHierarchy::getNumberOfClusters() const { return numberOfClusters; }
void ClusterHierarchy::updateRadiance() { if ( root != NULL ) root->updateRadiance(); }
void ClusterHierarchy::pushReceived() { if ( root != NULL ) root->pushReceived(ColorRgb()); }
ColorRgb ClusterHierarchy::getReceivedForFace(int faceIndex) const {
    if ( faceIndex < 0 || faceIndex >= patchNodes.size() || patchNodes.get(faceIndex) == NULL ) return ColorRgb();
    return patchNodes.get(faceIndex)->getAccumulatedReceived();
}

void ClusterHierarchy::markDiscontinuities() {
    if ( root != NULL ) root->markDiscontinuities();
}
