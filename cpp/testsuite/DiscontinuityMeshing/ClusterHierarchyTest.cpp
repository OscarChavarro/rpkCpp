#include <cmath>
#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterHierarchy.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterPair.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterTransport.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterRefinement.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/skin/PatchSet.h"

static bool near(double a, double b) { return std::fabs(a - b) < 1.0e-12; }

int main() {
    java::ArrayList<PatchMesh *> empty;
    ClusterHierarchy noScene(nullptr, empty);
    if ( noScene.getRoot() != nullptr || noScene.getNumberOfClusters() != 0 ) return 1;
    java::ArrayList<ClusterPair> pairs;
    ClusterPair::buildInitial(noScene.getRoot(), &pairs);
    if ( pairs.size() != 0 ) return 1;

    Vector3Dd p0(0, 0, 0), p1(2, 0, 0), p2(0, 2, 0);
    Vector3Dd q0(0, 0, 2), q1(0, 2, 2), q2(2, 0, 2);
    RpkVertex v0(&p0, nullptr, new java::ArrayList<Patch *>());
    RpkVertex v1(&p1, nullptr, new java::ArrayList<Patch *>());
    RpkVertex v2(&p2, nullptr, new java::ArrayList<Patch *>());
    RpkVertex v3(&q0, nullptr, new java::ArrayList<Patch *>());
    RpkVertex v4(&q1, nullptr, new java::ArrayList<Patch *>());
    RpkVertex v5(&q2, nullptr, new java::ArrayList<Patch *>());
    Patch first(3, &v0, &v1, &v2, nullptr, 1.0e-9);
    Patch second(3, &v3, &v4, &v5, nullptr, 1.0e-9);
    first.setFaceIndex(0);
    second.setFaceIndex(1);
    java::ArrayList<Patch *> patches;
    patches.add(&first);
    patches.add(&second);
    PatchSet geometry(&patches, 1.0e-9);
    geometry.setFaceIndexRange(0, 1);
    int nextId = 0;
    PatchMesh firstMesh(&first, 0, &nextId), secondMesh(&second, 1, &nextId);
    firstMesh.getRoot(0)->setRadiance(ColorRgb(1, 2, 3));
    secondMesh.getRoot(0)->setRadiance(ColorRgb(3, 4, 5));
    java::ArrayList<PatchMesh *> faces;
    faces.add(&firstMesh);
    faces.add(&secondMesh);
    ClusterHierarchy hierarchy(&geometry, faces);
    ClusterNode *root = hierarchy.getRoot();
    ClusterPair::buildInitial(root, &pairs);
    if ( pairs.size() != 2 || pairs.get(0).getReceiver().getFirstFace() != 0
      || pairs.get(0).getSource().getFirstFace() != 1 || pairs.get(1).getReceiver().getFirstFace() != 1
      || pairs.get(1).getSource().getFirstFace() != 0 ) return 4;
    {
        Scene scene;
        scene.patchList = new java::ArrayList<Patch *>();
        scene.patchList->add(&first);
        scene.patchList->add(&second);
        scene.clusteredRootGeometry = &geometry;
        scene.buildFaceTable();
        scene.buildSceneQuery();
        WorkerScratch scratch(scene.getSceneQuery());
        ClusterTransport transport;
        transport.evaluate(pairs.get(0), scene.getSceneQuery(), &scratch, 1.0e-9);
        if ( transport.hasCoincidentSamples() || !near(transport.getFormFactor(), 0.13288549160357901)
          || !near(transport.getMinimumFactor(), 0.12575160365262655)
          || !near(transport.getMaximumFactor(), 0.14400763064513925) ) return 5;
        if ( ClusterRefinement::decide(pairs.get(0), transport, 1.0e-6, 1.0) != ClusterRefinement::KEEP ) return 8;
        const ClusterEndpoint same(root->getChild(0));
        transport.evaluate(ClusterPair(same, same), scene.getSceneQuery(), &scratch, 1.0e-9);
        if ( !transport.hasCoincidentSamples() ) return 6;
        if ( ClusterRefinement::decide(ClusterPair(same, same), transport, 1.0e-6, 1.0)
          != ClusterRefinement::SPLIT_RECEIVER ) return 9;
    }
    if ( hierarchy.getNumberOfClusters() != 3 || root == nullptr || root->getId() != 0
      || root->getNumberOfChildren() != 2 || root->getChild(0)->getParent() != root
      || root->getChild(0)->getId() != 1 || root->getChild(1)->getId() != 2
      || root->getChild(0)->getMesh() != &firstMesh || root->getChild(1)->getMesh() != &secondMesh
      || root->getNumberOfSamples() != 4 || root->getSample(0) != firstMesh.getRoot(0)
      || root->getSample(1) != firstMesh.getRoot(0) || root->getSample(2) != secondMesh.getRoot(0)
      || root->getSample(3) != secondMesh.getRoot(0)
      || root->getFirstFace() != 0 || root->getLastFace() != 1 || !near(root->getArea(), 4)
      || !root->hasBoundingBox() || !near(root->getMinimum().x(), 0) || !near(root->getMaximum().y(), 2)
      || !near(root->getRadiance().r(), 2) || !near(root->getMinimumRadiance().g(), 2)
      || !near(root->getMaximumRadiance().b(), 5) ) return 2;
    secondMesh.getRoot(0)->setRadiance(ColorRgb(5, 6, 7));
    hierarchy.updateRadiance();
    if ( !near(root->getRadiance().r(), 3) || !near(root->getMaximumRadiance().b(), 7) ) return 3;
    root->setReceivedRadiance(ColorRgb(1, 2, 3));
    root->getChild(1)->setReceivedRadiance(ColorRgb(4, 5, 6));
    hierarchy.pushReceived();
    if ( !near(hierarchy.getReceivedForFace(0).r(), 1)
      || !near(hierarchy.getReceivedForFace(1).r(), 5)
      || !near(hierarchy.getReceivedForFace(1).b(), 9) ) return 7;
    std::puts("ClusterHierarchyTest: PASS");
    return 0;
}
