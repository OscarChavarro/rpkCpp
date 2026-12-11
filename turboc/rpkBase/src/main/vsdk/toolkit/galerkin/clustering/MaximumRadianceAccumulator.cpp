#include "vsdk/toolkit/galerkin/clustering/MaximumRadianceAccumulator.h"
MaximumRadianceAccumulator::MaximumRadianceAccumulator() {
    accumulatedRadiance.clear();
}

MaximumRadianceAccumulator::~MaximumRadianceAccumulator() {
}

ColorRgbMutable
MaximumRadianceAccumulator::getAccumulatedRadiance() const {
    return accumulatedRadiance;
}

void
MaximumRadianceAccumulator::apply(
    GalerkinElement *galerkinElement,
    const GalerkinState *galerkinState,
    double /*epsilon*/)
{
    ColorRgbMutable rad;
    if ( galerkinState->galerkinIterationMethod == GAUSS_SEIDEL ||
         galerkinState->isJacobi() ) {
        rad = galerkinElement->getRadiance()[0];
    } else {
        rad = galerkinElement->getUnShotRadiance()[0];
    }
    accumulatedRadiance.maximum(accumulatedRadiance, rad);
}
