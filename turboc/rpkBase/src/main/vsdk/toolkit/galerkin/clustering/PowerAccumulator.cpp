#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/galerkin/clustering/PowerAccumulator.h"

PowerAccumulator::PowerAccumulator(
    ColorRgbMutable inSourceRadiance,
    Vector3Dd inSamplePoint)
{
    sourceRadiance = inSourceRadiance;
    samplePoint = inSamplePoint;
    accumulatedRadiance.clear();
}

PowerAccumulator::~PowerAccumulator() {
}

ColorRgbMutable
PowerAccumulator::getAccumulatedRadiance() const {
    return accumulatedRadiance;
}

/**
Accumulates this leaf contribution towards the sample point of the operation.
The contribution is weighted by projected area (cosine term and patch area),
uses the radiance channel that matches the current Galerkin iteration mode,
and ignores intra-cluster visibility.
*/
void
PowerAccumulator::apply(
    GalerkinElement *galerkinElement,
    const GalerkinState *galerkinState,
    double epsilon)
{
    double srcOs;
    double dist;
    Vector3Dd dir;
    ColorRgbMutable rad;

    dir = samplePoint.subtract(galerkinElement->getPatch()->midPoint);
    dist = dir.length();
    if ( dist < epsilon ) {
        srcOs = 1.0;
    } else {
        srcOs = dir.dotProduct(galerkinElement->getPatch()->normal) / dist;
    }
    if ( srcOs <= 0.0 ) {
        // Receiver point is behind the src
        return;
    }

    if ( galerkinState->galerkinIterationMethod == GAUSS_SEIDEL ||
         galerkinState->isJacobi() ) {
        rad = galerkinElement->getRadiance()[0];
    } else {
        rad = galerkinElement->getUnShotRadiance()[0];
    }

    accumulatedRadiance.addScaled(sourceRadiance, srcOs * galerkinElement->getArea(), rad);
}
