#include "vsdk/toolkit/galerkin/processing/visitors/MaximumRadianceVisitor.h"
MaximumRadianceVisitor::MaximumRadianceVisitor() {
    accumulatedRadiance.clear();
}

MaximumRadianceVisitor::~MaximumRadianceVisitor() {
}

ColorRgbMutable
MaximumRadianceVisitor::getAccumulatedRadiance() const {
    return accumulatedRadiance;
}

void
MaximumRadianceVisitor::visit(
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
