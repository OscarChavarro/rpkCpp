#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ScratchRenderer.h"

ScratchRenderer::ScratchRenderer(Vector3Dd inEyePoint, ScratchVisibilityBuffer &inTarget):
    eyePoint(inEyePoint),
    target(inTarget)
{
}

ScratchRenderer::~ScratchRenderer() {
}

void
ScratchRenderer::apply(
    GalerkinElement *galerkinElementRef,
    const GalerkinState * /*galerkinState*/,
    double epsilon)
{
    const PlanarFace &face = galerkinElementRef->getFace();
    Vector3Dd v[4];

    // Backface culling test: only render the element if it is turned towards
    // the current eye point
    if ( face.getNormal().dotProduct(eyePoint) + face.getPlaneConstant() < epsilon ) {
        return;
    }

    for ( int i = 0; i < face.getNumberOfVertices(); i++ ) {
        v[i] = face.getPosition(i);
    }

    target.drawPolygon(face.getNumberOfVertices(), v, galerkinElementRef);
}
