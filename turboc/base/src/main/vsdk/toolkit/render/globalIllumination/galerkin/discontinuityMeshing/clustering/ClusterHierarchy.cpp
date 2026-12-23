#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterHierarchy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"

ClusterNode *ClusterHierarchy::buildFaces(int first, int last, const ArrayList<PatchMesh *> &faces) {
    if ( first > last ) return NULL;
    if ( first == last ) return faces.get(first) != NULL ? new ClusterNode(faces.get(first)) : NULL;
    const int middle = first + (last - first) / 2;
    ClusterNode *left = buildFaces(first, middle, faces);
    ClusterNode *right = buildFaces(middle + 1, last, faces);
    if ( left == NULL ) return right;
    if ( right == NULL ) return left;
    ClusterNode *node = new ClusterNode();
    node->addChild(left);
    node->addChild(right);
    return node;
}

ClusterNode *ClusterHierarchy::buildGeometry(
    const GalerkinGeometryTable *geometries, int node, const ArrayList<PatchMesh *> &faces)
{
    if ( geometries == NULL || node < 0 || geometries->getFirstFace(node) > geometries->getLastFace(node) ) {
        return NULL;
    }
    if ( !geometries->isAggregate(node) ) {
        return buildFaces(geometries->getFirstFace(node), geometries->getLastFace(node), faces);
    }
    ClusterNode *cluster = new ClusterNode();
    for ( int i = 0; i < geometries->getNumberOfItems(node); i++ ) {
        ClusterNode *child = buildGeometry(geometries, geometries->getItem(node, i), faces);
        if ( child != NULL ) cluster->addChild(child);
    }
    if ( cluster->getNumberOfChildren() == 0 ) {
        delete cluster;
        return NULL;
    }
    return cluster;
}

void ClusterHierarchy::assignIds(ClusterNode *node) {
    node->setId(numberOfClusters++);
    if ( node->getMesh() != NULL ) {
        patchNodes.set(node->getFirstFace(), node);
        node->getMesh()->setClusterNode(node);
    }
    for ( int i = 0; i < node->getNumberOfChildren(); i++ ) assignIds(node->getChild(i));
}

ClusterHierarchy::ClusterHierarchy(
    const GalerkinGeometryTable *geometries, int rootNode, const ArrayList<PatchMesh *> &faces):
    root(buildGeometry(geometries, rootNode, faces)), numberOfClusters(0), patchNodes()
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
