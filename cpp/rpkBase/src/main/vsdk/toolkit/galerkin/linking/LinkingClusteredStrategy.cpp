#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/galerkin/linking/LinkingClusteredStrategy.h"

MemoryPool<double> LinkingClusteredStrategy::linkingClusteredPool;
bool LinkingClusteredStrategy::linkingClusteredPoolInitialized = false;

void
LinkingClusteredStrategy::ensureLinkingClusteredPool() {
    if ( !linkingClusteredPoolInitialized ) {
        linkingClusteredPool.init(2 * 1024 * 1024);
        linkingClusteredPoolInitialized = true;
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
    GalerkinElement *receiverElement = nullptr;
    GalerkinElement *sourceElement = nullptr;

    switch ( role ) {
        case GalerkinRole::RECEIVER:
            receiverElement = element;
            sourceElement = galerkinState->topCluster;
            break;
        case GalerkinRole::SOURCE:
            sourceElement = element;
            receiverElement = galerkinState->topCluster;
            break;
        default:
            Logger::reportMessage("LinkingClusteredStrategy", Logger::FATAL_ERROR, "createInitialLinkWithTopCluster", "Invalid role");
    }

    if ( receiverElement == nullptr || sourceElement == nullptr ) {
        return;
    }

    // Assume no light transport (overlapping receiver and source)
    double *K;
    double *deltaK;
    bool kFromPool = false;
    bool deltaFromPool = false;
    ensureLinkingClusteredPool();

    if ( receiverElement->getBasisSize() * sourceElement->getBasisSize() == 1 ) {
        K = linkingClusteredPool.allocate(1);
        if ( K == nullptr ) {
            if ( linkingClusteredPool.expand(1024) ) {
                K = linkingClusteredPool.allocate(1);
            }
        }
        if ( K != nullptr ) {
            kFromPool = true;
        } else {
            K = new double[1];
        }
        K[0] = 0.0;
    } else {
        constexpr int KSize = GalerkinBasis::MAX_BASIS_SIZE * GalerkinBasis::MAX_BASIS_SIZE;
        K = linkingClusteredPool.allocate(KSize);
        if ( K == nullptr ) {
            if ( linkingClusteredPool.expand(KSize * 128) ) {
                K = linkingClusteredPool.allocate(KSize);
            }
        }
        if ( K != nullptr ) {
            kFromPool = true;
        } else {
            K = new double[KSize];
        }
        for ( int i = 0; i < receiverElement->getBasisSize() * sourceElement->getBasisSize(); i++ ) {
            K[i] = 0.0;
        }
    }
    deltaK = linkingClusteredPool.allocate(1);
    if ( deltaK == nullptr ) {
        if ( linkingClusteredPool.expand(1024) ) {
            deltaK = linkingClusteredPool.allocate(1);
        }
    }
    if ( deltaK != nullptr ) {
        deltaFromPool = true;
    } else {
        deltaK = new double[1];
    }
    deltaK[0] = java::Double::MAX_VALUE; // Huge value error on the form factor

    Interaction *newLink = Interaction::create(
        galerkinState,
        receiverElement,
        sourceElement,
        K,
        deltaK[0],
        receiverElement->getBasisSize(),
        sourceElement->getBasisSize(),
        1,
        128
    );

    if ( kFromPool ) {
        if ( receiverElement->getBasisSize() * sourceElement->getBasisSize() == 1 ) {
            linkingClusteredPool.free(1);
        } else {
            linkingClusteredPool.free(GalerkinBasis::MAX_BASIS_SIZE * GalerkinBasis::MAX_BASIS_SIZE);
        }
    } else {
        delete[] K;
    }
    if ( deltaFromPool ) {
        linkingClusteredPool.free(1);
    } else {
        delete[] deltaK;
    }

    // Store interactions with the source patch for the progressive radiosity method
    // and with the receiving patch for gathering methods
    if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
        sourceElement->addInteraction(newLink);
    } else {
        receiverElement->addInteraction(newLink);
    }
}
