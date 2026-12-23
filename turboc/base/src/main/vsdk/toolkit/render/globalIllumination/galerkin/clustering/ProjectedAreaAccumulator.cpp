#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ProjectedAreaAccumulator.h"

ProjectedAreaAccumulator::ProjectedAreaAccumulator() {
    totalProjectedArea = 0.0;
}

ProjectedAreaAccumulator::~ProjectedAreaAccumulator() {
}

void
ProjectedAreaAccumulator::apply(
    GalerkinElement *galerkinElement,
    const GalerkinState * /*galerkinState*/,
    double epsilon) {
    totalProjectedArea += ClusterTraversalStrategy::srfcPrjctAreaTSmplPnt(galerkinElement, epsilon);
}

double
ProjectedAreaAccumulator::getTotalProjectedArea() const {
    return totalProjectedArea;
}
