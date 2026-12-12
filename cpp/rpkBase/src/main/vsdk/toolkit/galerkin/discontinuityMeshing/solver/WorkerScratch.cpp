#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/solver/WorkerScratch.h"

WorkerScratch::WorkerScratch(const SceneQuery *sceneQuery):
    sceneQueryWorkspace(new SceneQueryWorkspace(*sceneQuery)),
    hitStore(),
    clipper(),
    splitRequests(),
    shadowRays(0),
    linksToRefine(0)
{
}

WorkerScratch::~WorkerScratch() {
    delete sceneQueryWorkspace;
}

SceneQueryWorkspace *
WorkerScratch::getSceneQueryWorkspace() {
    return sceneQueryWorkspace;
}

RpkRayHit *
WorkerScratch::getHitStore() {
    return &hitStore;
}

WeilerAthertonPolygonClipper *
WorkerScratch::getClipper() {
    return &clipper;
}

java::ArrayList<TriangleElement *> *
WorkerScratch::getSplitRequests() {
    return &splitRequests;
}

long long
WorkerScratch::getShadowRays() const {
    return shadowRays;
}

void
WorkerScratch::countShadowRay() {
    shadowRays++;
}

long long
WorkerScratch::getLinksToRefine() const {
    return linksToRefine;
}

void
WorkerScratch::countLinkToRefine() {
    linksToRefine++;
}

void
WorkerScratch::clearLinksToRefine() {
    linksToRefine = 0;
}
