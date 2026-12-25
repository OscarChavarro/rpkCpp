#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/OrientedGatherer.h"

OrientedGatherer::OrientedGatherer(Interaction *inLinkRef, ColorRgb *inSourceRadianceRef) {
    linkRef = inLinkRef;
    sourceRadianceRef = inSourceRadianceRef;
}

OrientedGatherer::~OrientedGatherer() {
}

/**
Element is a surface element belonging to the receiver cluster
in the interaction. This routines gathers radiance to this receiver
surface, taking into account the projected area of the receiver
towards the midpoint of the source, ignoring visibility in the receiver
cluster
*/
void
OrientedGatherer::apply(
    GalerkinElement *galerkinElementRef,
    const GalerkinState */*galerkinState*/,
    double epsilon)
{
    // rcv is a cluster, so it's total area divided by 4 (average projected area)
    // was used to compute link->K
    double areaFactor = ClusterTraversalStrategy::srfcPrjctAreaTSmplPnt(galerkinElementRef, epsilon) /
                        (0.25 * linkRef->getReceiverElement()->getArea());

    ClusterTraversalStrategy::isotropicGatherRadiance(galerkinElementRef, areaFactor, linkRef, sourceRadianceRef);
}
