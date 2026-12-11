#include "vsdk/toolkit/galerkin/clustering/MaximumRadianceAccumulator.h"
MaximumRadianceAccumulator::MaximumRadianceAccumulator(): accumulatedRadiance{0.0, 0.0, 0.0} {
}

MaximumRadianceAccumulator::~MaximumRadianceAccumulator() {
}

ColorRgb
MaximumRadianceAccumulator::getAccumulatedRadiance() const {
    return ColorRgb(accumulatedRadiance[0], accumulatedRadiance[1], accumulatedRadiance[2]);
}

void
MaximumRadianceAccumulator::apply(
    GalerkinElement *galerkinElement,
    const GalerkinState *galerkinState,
    double /*epsilon*/)
{
    const auto *sourceRadiance =
        galerkinState->galerkinIterationMethod == GalerkinIterationMethod::GAUSS_SEIDEL ||
        galerkinState->isJacobi()
        ? &galerkinElement->getRadiance()[0]
        : &galerkinElement->getUnShotRadiance()[0];
    const double sample[3] = {
        sourceRadiance->getR(), sourceRadiance->getG(), sourceRadiance->getB()};
    for ( int i = 0; i < 3; i++ ) {
        accumulatedRadiance[i] = accumulatedRadiance[i] > sample[i] ? accumulatedRadiance[i] : sample[i];
    }
}
