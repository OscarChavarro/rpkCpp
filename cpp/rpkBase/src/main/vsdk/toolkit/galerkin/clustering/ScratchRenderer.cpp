#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/galerkin/clustering/ScratchRenderer.h"

ScratchRenderer::ScratchRenderer(Vector3Dd inEyePoint, ScratchVisibilityBuffer &inTarget):
    eyePoint(inEyePoint),
    target(inTarget)
{
}

ScratchRenderer::~ScratchRenderer() {
}

void
ScratchRenderer::apply(
    GalerkinElement *galerkinElement,
    const GalerkinState * /*galerkinState*/,
    double epsilon)
{
    const Patch *patch = galerkinElement->getPatch();
    Vector3Dd v[4];

    // Backface culling test: only render the element if it is turned towards
    // the current eye point
    if ( patch->getNormal().dotProduct(eyePoint) + patch->getPlaneConstant() < epsilon ) {
        return;
    }

    for ( int i = 0; i < patch->getNumberOfVertices(); i++ ) {
        v[i] = *patch->getVertices()[i]->point;
    }

    target.drawPolygon(patch->getNumberOfVertices(), v, galerkinElement);
}
