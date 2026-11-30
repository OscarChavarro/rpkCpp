#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/galerkin/processing/visitors/PowerAccumulatorVisitor.h"

PowerAccumulatorVisitor::PowerAccumulatorVisitor(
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

PowerAccumulatorVisitor::~PowerAccumulatorVisitor() {
}

ColorRgb
PowerAccumulatorVisitor::getAccumulatedRadiance() const {
    return ColorRgb(accumulatedRadiance[0], accumulatedRadiance[1], accumulatedRadiance[2]);
}

/**
Accumulates this leaf contribution towards the visitor sample point.
The contribution is weighted by projected area (cosine term and patch area),
uses the radiance channel that matches the current Galerkin iteration mode,
and ignores intra-cluster visibility.
*/
void
PowerAccumulatorVisitor::visit(
    GalerkinElement *galerkinElement,
    const GalerkinState *galerkinState,
    double epsilon)
{
    double srcOs;
    double dist;
    Vector3Dd dir;

    dir = samplePoint.subtract(galerkinElement->getPatch()->midPoint());
    dist = dir.length();
    if ( dist < epsilon ) {
        srcOs = 1.0;
    } else {
        srcOs = dir.dotProduct(galerkinElement->getPatch()->getNormal()) / dist;
    }
    if ( srcOs <= 0.0 ) {
        // Receiver point is behind the src
        return;
    }

    const auto *source =
        galerkinState->galerkinIterationMethod == GalerkinIterationMethod::GAUSS_SEIDEL ||
        galerkinState->isJacobi()
        ? &galerkinElement->getRadiance()[0]
        : &galerkinElement->getUnShotRadiance()[0];
    const double scale = srcOs * galerkinElement->getArea();
    accumulatedRadiance[0] = sourceRadiance[0] + scale * source->getR();
    accumulatedRadiance[1] = sourceRadiance[1] + scale * source->getG();
    accumulatedRadiance[2] = sourceRadiance[2] + scale * source->getB();
}
