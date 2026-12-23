#include <cmath>
#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterHierarchy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterPair.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterTransport.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterRefinement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleSplitter.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LinkShader.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/PointFormFactor.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/galerkin/GalerkinSceneTables.h"
#include "vsdk/toolkit/galerkin/GalerkinSceneVisibility.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/PatchSet.h"

static bool near(double a, double b) { return std::fabs(a - b) < 1.0e-12; }

int main() {
    java::ArrayList<PatchMesh *> empty;
    ClusterHierarchy noScene(nullptr, -1, empty);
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
    PhongMaterial material("diffuse", new PhongLobe(ColorRgb(0.5, 0.5, 0.5), ColorRgb(), 1.0),
        nullptr, nullptr, nullptr, false);
    Patch first(3, &v0, &v1, &v2, nullptr, 1.0e-9);
    Patch second(3, &v3, &v4, &v5, nullptr, 1.0e-9);
    first.setFaceIndex(0);
    first.setMaterial(&material);
    second.setFaceIndex(1);
    java::ArrayList<Patch *> patches;
    patches.add(&first);
    patches.add(&second);
    PatchSet geometry(&patches, 1.0e-9);
    geometry.setFaceIndexRange(0, 1);
    GalerkinFaceTable faceTable;
    GalerkinSceneTables::addFace(&faceTable, &first);
    GalerkinSceneTables::addFace(&faceTable, &second);
    GalerkinGeometryTable geometries;
    const int geometryRoot = GalerkinSceneTables::addGeometryNode(&geometries, &geometry);
    int nextId = 0;
    PatchMesh firstMesh(faceTable, 0, 0, 0, &nextId), secondMesh(faceTable, 1, -1, 1, &nextId);
    firstMesh.getRoot(0)->setRadiance(ColorRgb(1, 2, 3));
    secondMesh.getRoot(0)->setRadiance(ColorRgb(3, 4, 5));
    java::ArrayList<PatchMesh *> faces;
    faces.add(&firstMesh);
    faces.add(&secondMesh);
    ClusterHierarchy hierarchy(&geometries, geometryRoot, faces);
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
        const GalerkinSceneVisibility visibility(&scene);
        WorkerScratch scratch(&visibility);
        ClusterTransport transport;
        transport.evaluate(pairs.get(0), &visibility, &scratch, 1.0e-9);
        if ( transport.hasCoincidentSamples() || !near(transport.getFormFactor(), 0.13288549160357901)
          || !near(transport.getMinimumFactor(), 0.12575160365262655)
          || !near(transport.getMaximumFactor(), 0.14400763064513925) ) return 5;
        if ( ClusterRefinement::decide(pairs.get(0), transport, 1.0e-6, 1.0) != ClusterRefinement::KEEP ) return 8;
        const ClusterEndpoint same(root->getChild(0));
        transport.evaluate(ClusterPair(same, same), &visibility, &scratch, 1.0e-9);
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
    TriangleElement *triangle = firstMesh.getRoot(0);
    triangle->setClusterReceived(ColorRgb(7, 8, 9));
    TriangleSplitter::split(triangle, &nextId, 0.0, firstMesh.getLengthTolerance());
    TriangleElement *leaf = triangle->getChild(0);
    leaf->setClusterReceived(ColorRgb(0.5, 0.5, 0.5));
    const Vector2Dd point = leaf->getPlaneCentroid();
    for ( int method = LinkShader::METHOD_B; method <= LinkShader::METHOD_D; method++ ) {
        const ColorRgb value = LinkShader::radianceAt(static_cast<LinkShader::Method>(method), &firstMesh,
            leaf, point, true, nullptr, nullptr, 1.0e-9);
        if ( !near(value.r(), 4.25) || !near(value.g(), 5.25) || !near(value.b(), 6.25) ) return 10;
    }
    const ColorRgb flat = LinkShader::radianceAt(LinkShader::METHOD_A, &firstMesh, leaf, point,
        false, nullptr, nullptr, 1.0e-9);
    if ( !near(flat.r(), 1) || !near(flat.g(), 2) || !near(flat.b(), 3) ) return 11;
    TriangleElement *source = secondMesh.getRoot(0);
    leaf->addLink(new TriangleLink(leaf, source, 0.1, 0.1, 0.1, 0.2, ShadowRegions::PARTIAL));
    Vector3Dd corners[3];
    for ( int i = 0; i < 3; i++ ) corners[i] = source->getSpaceVertex(i);
    const double factor = PointFormFactor::toTriangle(firstMesh.getFrame().toSpace(point),
        firstMesh.getFrame().getNormal(), corners, secondMesh.getFrame().getNormal());
    if ( factor <= 0.0 ) return 12;
    for ( int method = LinkShader::METHOD_B; method <= LinkShader::METHOD_D; method++ ) {
        const ColorRgb value = LinkShader::radianceAt(static_cast<LinkShader::Method>(method), &firstMesh,
            leaf, point, false, nullptr, nullptr, 1.0e-9);
        if ( !near(value.r(), 4.25 + 0.25 * factor * 5)
          || !near(value.g(), 5.25 + 0.25 * factor * 6)
          || !near(value.b(), 6.25 + 0.25 * factor * 7) ) return 13;
    }
    std::puts("ClusterHierarchyTest: PASS");
    return 0;
}
