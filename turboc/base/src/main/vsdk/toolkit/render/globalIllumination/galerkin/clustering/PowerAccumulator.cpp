#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/PowerAccumulator.h"

PowerAccumulator::PowerAccumulator(
    const ColorRgb &inSourceRadiance,
    Vector3Dd inSamplePoint)
{
    sourceRadiance[0] = inSourceRadiance.getR();
    sourceRadiance[1] = inSourceRadiance.getG();
    sourceRadiance[2] = inSourceRadiance.getB();
    samplePoint = inSamplePoint;
    accumulatedRadiance[0] = 0.0;
    accumulatedRadiance[1] = 0.0;
    accumulatedRadiance[2] = 0.0;
}

PowerAccumulator::~PowerAccumulator() {
}

ColorRgb
PowerAccumulator::getAccumulatedRadiance() const {
    return ColorRgb(accumulatedRadiance[0], accumulatedRadiance[1], accumulatedRadiance[2]);
}

/**
Accumulates this leaf contribution towards the sample point of the operation.
The contribution is weighted by projected area (cosine term and patch area),
uses the radiance channel that matches the current Galerkin iteration mode,
and ignores intra-cluster visibility.
*/
void
PowerAccumulator::apply(
    GalerkinElement *galerkinElementRef,
    const GalerkinState *galerkinStateRef,
    double epsilon)
{
    double srcOs;
    double dist;
    Vector3Dd dir;

    dir = samplePoint.subtract(galerkinElementRef->getFace().getMidPoint());
    dist = dir.length();
    if ( dist < epsilon ) {
        srcOs = 1.0;
    } else {
        srcOs = dir.dotProduct(galerkinElementRef->getFace().getNormal()) / dist;
    }
    if ( srcOs <= 0.0 ) {
        // Receiver point is behind the src
        return;
    }

    /// BORROW: a member; valid in this function; never deleted here.
    const ColorRgb *sourceRef =
        galerkinStateRef->getGalerkinIterationMethod() == GAUSS_SEIDEL ||
        galerkinStateRef->isJacobi()
        ? &galerkinElementRef->getRadiance()[0]
        : &galerkinElementRef->getUnShotRadiance()[0];
    const double scale = srcOs * galerkinElementRef->getArea();
    accumulatedRadiance[0] = sourceRadiance[0] + scale * sourceRef->getR();
    accumulatedRadiance[1] = sourceRadiance[1] + scale * sourceRef->getG();
    accumulatedRadiance[2] = sourceRadiance[2] + scale * sourceRef->getB();
}
