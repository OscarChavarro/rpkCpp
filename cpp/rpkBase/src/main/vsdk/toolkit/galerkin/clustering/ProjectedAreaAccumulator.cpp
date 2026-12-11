#include "vsdk/toolkit/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/galerkin/clustering/ProjectedAreaAccumulator.h"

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
    totalProjectedArea += ClusterTraversalStrategy::surfaceProjectedAreaToSamplePoint(galerkinElement, epsilon);
}

double
ProjectedAreaAccumulator::getTotalProjectedArea() const {
    return totalProjectedArea;
}
