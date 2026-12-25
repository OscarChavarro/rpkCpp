#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"

WorkerScratch::WorkerScratch(const GalerkinVisibilityQuery *visibilityQueryRef):
    visibilityWorkspace(visibilityQueryRef->newWorkspace()),
    clipper(),
    splitRequests(),
    shadowRays(0),
    linksToRefine(0)
{
}

WorkerScratch::~WorkerScratch() {
    delete visibilityWorkspace;
}

GalerkinVisibilityWorkspace *
WorkerScratch::getVisibilityWorkspace() {
    return visibilityWorkspace;
}

WeilerAthertonPolygonClipper *
WorkerScratch::getClipper() {
    return &clipper;
}

ArrayList<TriangleElement *> *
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
