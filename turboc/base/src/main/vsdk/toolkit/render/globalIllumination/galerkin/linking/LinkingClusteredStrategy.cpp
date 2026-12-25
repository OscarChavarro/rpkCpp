#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/linking/LinkingClusteredStrategy.h"

/**
Creates an initial link between the given element and the top cluster
*/
void
LinkingClusteredStrategy::createInitialLinks(
    GalerkinElement *elementRef,
    GalerkinRole role,
    GalerkinState *galerkinStateRef)
{
    /// BORROW: parameter `elementRef`, result of `GalerkinState::getTopCluster`; valid in this
    /// function; never deleted here.
    GalerkinElement *receiverElementRef = NULL;
    /// BORROW: parameter `elementRef`, result of `GalerkinState::getTopCluster`; valid in this
    /// function; never deleted here.
    GalerkinElement *sourceElementRef = NULL;

    switch ( role ) {
        case RECEIVER:
            receiverElementRef = elementRef;
            sourceElementRef = galerkinStateRef->getTopCluster();
            break;
        case SOURCE:
            sourceElementRef = elementRef;
            receiverElementRef = galerkinStateRef->getTopCluster();
            break;
        default:
            Logger::reportMessage("LinkingClusteredStrategy", Logger::FATAL_ERROR, "createInitialLinkWithTopCluster", "Invalid role");
    }

    if ( receiverElementRef == NULL || sourceElementRef == NULL ) {
        return;
    }

    // Assume no light transport (overlapping receiver and source)
    double K[GalerkinBasis::MAX_BASIS_SIZE * GalerkinBasis::MAX_BASIS_SIZE];
    for ( int i = 0; i < receiverElementRef->getBasisSize() * sourceElementRef->getBasisSize(); i++ ) {
        K[i] = 0.0;
    }
    const double deltaK = Double::MAX_VALUE; // Huge value error on the form factor

    /// BORROW: result of `Interaction::create`; valid in this function; never deleted here.
    Interaction *newLinkRef = Interaction::create(
        galerkinStateRef,
        receiverElementRef,
        sourceElementRef,
        K,
        deltaK,
        receiverElementRef->getBasisSize(),
        sourceElementRef->getBasisSize(),
        1,
        128
    );

    // Store interactions with the source patch for the progressive radiosity method
    // and with the receiving patch for gathering methods
    if ( galerkinStateRef->getGalerkinIterationMethod() == SOUTH_WELL ) {
        sourceElementRef->addInteraction(newLinkRef);
    } else {
        receiverElementRef->addInteraction(newLinkRef);
    }
}
