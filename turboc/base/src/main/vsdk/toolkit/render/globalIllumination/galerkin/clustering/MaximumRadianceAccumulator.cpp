#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/MaximumRadianceAccumulator.h"
MaximumRadianceAccumulator::MaximumRadianceAccumulator() {
    accumulatedRadiance[0] = 0.0;
    accumulatedRadiance[1] = 0.0;
    accumulatedRadiance[2] = 0.0;
}

MaximumRadianceAccumulator::~MaximumRadianceAccumulator() {
}

ColorRgb
MaximumRadianceAccumulator::getAccumulatedRadiance() const {
    return ColorRgb(accumulatedRadiance[0], accumulatedRadiance[1], accumulatedRadiance[2]);
}

void
MaximumRadianceAccumulator::apply(
    GalerkinElement *galerkinElementRef,
    const GalerkinState *galerkinStateRef,
    double /*epsilon*/)
{
    /// BORROW: a member; valid in this function; never deleted here.
    const ColorRgb *sourceRadianceRef =
        galerkinStateRef->getGalerkinIterationMethod() == GAUSS_SEIDEL ||
        galerkinStateRef->isJacobi()
        ? &galerkinElementRef->getRadiance()[0]
        : &galerkinElementRef->getUnShotRadiance()[0];
    const double sample[3] = {
        sourceRadianceRef->getR(), sourceRadianceRef->getG(), sourceRadianceRef->getB()};
    for ( int i = 0; i < 3; i++ ) {
        accumulatedRadiance[i] = accumulatedRadiance[i] > sample[i] ? accumulatedRadiance[i] : sample[i];
    }
}
