#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterHierarchy.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/skin/Compound.h"

ClusterNode *ClusterHierarchy::buildFaces(int first, int last, const java::ArrayList<PatchMesh *> &faces) {
    if ( first > last ) return nullptr;
    if ( first == last ) return faces.get(first) != nullptr ? new ClusterNode(faces.get(first)) : nullptr;
    const int middle = first + (last - first) / 2;
    ClusterNode *left = buildFaces(first, middle, faces);
    ClusterNode *right = buildFaces(middle + 1, last, faces);
    if ( left == nullptr ) return right;
    if ( right == nullptr ) return left;
    ClusterNode *node = new ClusterNode();
    node->addChild(left);
    node->addChild(right);
    return node;
}

ClusterNode *ClusterHierarchy::buildGeometry(const RpkGeometry *geometry, const java::ArrayList<PatchMesh *> &faces) {
    if ( geometry == nullptr || geometry->getFirstFaceIndex() > geometry->getLastFaceIndex() ) return nullptr;
    if ( geometry->className != GeometryClassId::COMPOUND ) {
        return buildFaces(geometry->getFirstFaceIndex(), geometry->getLastFaceIndex(), faces);
    }
    ClusterNode *node = new ClusterNode();
    const java::ArrayList<RpkGeometry *> *children = static_cast<const Compound *>(geometry)->children;
    for ( int i = 0; children != nullptr && i < children->size(); i++ ) {
        ClusterNode *child = buildGeometry(children->get(i), faces);
        if ( child != nullptr ) node->addChild(child);
    }
    if ( node->getNumberOfChildren() == 0 ) {
        delete node;
        return nullptr;
    }
    return node;
}

void ClusterHierarchy::assignIds(ClusterNode *node) {
    node->setId(numberOfClusters++);
    if ( node->getMesh() != nullptr ) {
        patchNodes.set(node->getFirstFace(), node);
        node->getMesh()->setClusterNode(node);
    }
    for ( int i = 0; i < node->getNumberOfChildren(); i++ ) assignIds(node->getChild(i));
}

ClusterHierarchy::ClusterHierarchy(const RpkGeometry *geometry, const java::ArrayList<PatchMesh *> &faces):
    root(buildGeometry(geometry, faces)), numberOfClusters(0), patchNodes()
{
    for ( int i = 0; i < faces.size(); i++ ) patchNodes.add(nullptr);
    if ( root != nullptr ) {
        root->finish();
        assignIds(root);
        root->updateRadiance();
    }
}

ClusterHierarchy::~ClusterHierarchy() { delete root; }
ClusterNode *ClusterHierarchy::getRoot() const { return root; }
int ClusterHierarchy::getNumberOfClusters() const { return numberOfClusters; }
void ClusterHierarchy::updateRadiance() { if ( root != nullptr ) root->updateRadiance(); }
void ClusterHierarchy::pushReceived() { if ( root != nullptr ) root->pushReceived(ColorRgb()); }
ColorRgb ClusterHierarchy::getReceivedForFace(int faceIndex) const {
    if ( faceIndex < 0 || faceIndex >= patchNodes.size() || patchNodes.get(faceIndex) == nullptr ) return ColorRgb();
    return patchNodes.get(faceIndex)->getAccumulatedReceived();
}

void ClusterHierarchy::markDiscontinuities() {
    if ( root != nullptr ) root->markDiscontinuities();
}
