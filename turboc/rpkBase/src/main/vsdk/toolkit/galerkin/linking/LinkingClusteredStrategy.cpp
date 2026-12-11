#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/galerkin/linking/LinkingClusteredStrategy.h"

static MemoryPool<double> gLinkingClusteredPool;
static bool gLinkingClusteredPoolInitialized = false;

static void ensureLinkingClusteredPool() {
    if ( !gLinkingClusteredPoolInitialized ) {
        gLinkingClusteredPool.init(2 * 1024 * 1024);
        gLinkingClusteredPoolInitialized = true;
    }
}

/**
Creates an initial link between the given element and the top cluster
*/
void
LinkingClusteredStrategy::createInitialLinks(
    GalerkinElement *element,
    GalerkinRole role,
    GalerkinState *galerkinState)
{
    GalerkinElement *receiverElement = NULL;
    GalerkinElement *sourceElement = NULL;

    switch ( role ) {
        case RECEIVER:
            receiverElement = element;
            sourceElement = galerkinState->topCluster;
            break;
        case SOURCE:
            sourceElement = element;
            receiverElement = galerkinState->topCluster;
            break;
        default:
            Logger::reportMessage("LinkingClusteredStrategy", Logger::FATAL_ERROR, "createInitialLinkWithTopCluster", "Invalid role");
    }

    if ( receiverElement == NULL || sourceElement == NULL ) {
        return;
    }

    // Assume no light transport (overlapping receiver and source)
    double *K;
    const double deltaK = Double::MAX_VALUE; // Huge value error on the form factor
    bool kFromPool = false;
    ensureLinkingClusteredPool();

    if ( receiverElement->getBasisSize() * sourceElement->getBasisSize() == 1 ) {
        K = gLinkingClusteredPool.allocate(1);
        if ( K == NULL ) {
            if ( gLinkingClusteredPool.expand(1024) ) {
                K = gLinkingClusteredPool.allocate(1);
            }
        }
        if ( K != NULL ) {
            kFromPool = true;
        } else {
            K = new double[1];
        }
        K[0] = 0.0;
    } else {
        const int KSize = GALERKIN_MAX_BASIS_SIZE * GALERKIN_MAX_BASIS_SIZE;
        K = gLinkingClusteredPool.allocate(KSize);
        if ( K == NULL ) {
            if ( gLinkingClusteredPool.expand(KSize * 128) ) {
                K = gLinkingClusteredPool.allocate(KSize);
            }
        }
        if ( K != NULL ) {
            kFromPool = true;
        } else {
            K = new double[KSize];
        }
        for ( int i = 0; i < receiverElement->getBasisSize() * sourceElement->getBasisSize(); i++ ) {
            K[i] = 0.0;
        }
    }
    Interaction *newLink = Interaction::create(
        galerkinState,
        receiverElement,
        sourceElement,
        K,
        deltaK,
        receiverElement->getBasisSize(),
        sourceElement->getBasisSize(),
        1,
        128
    );

    if ( kFromPool ) {
        if ( receiverElement->getBasisSize() * sourceElement->getBasisSize() == 1 ) {
            gLinkingClusteredPool.free(1);
        } else {
            gLinkingClusteredPool.free(GALERKIN_MAX_BASIS_SIZE * GALERKIN_MAX_BASIS_SIZE);
        }
    } else {
        delete[] K;
    }

    // Store interactions with the source patch for the progressive radiosity method
    // and with the receiving patch for gathering methods
    if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
        sourceElement->addInteraction(newLink);
    } else {
        receiverElement->addInteraction(newLink);
    }
}
