#include "vsdk/toolkit/material/RendererConfiguration.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/McradP.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"

/**
Disposes previously allocated coefficients
*/
void
Coefficientsmcrad::disposeCoefficients(StochasticRadiosityElement *elem) {
    if ( elem->basis && elem->basis != &StochasticRadiosityBasisState::activeState().dummyBasis && elem->getRadiance() ) {
        delete[] elem->getRadiance();
        delete[] elem->getUnShotRadiance();
        delete[] elem->getReceivedRadiance();
    }
    Coefficientsmcrad::initCoefficients(elem);
}

/**
Determines basis based on element type and currently desired approximation
*/
GalerkinBasis *
Coefficientsmcrad::actualBasis(const StochasticRadiosityElement *elem) {
    if ( elem->isCluster() ) {
        return &StochasticRadiosityBasisState::activeState().clusterBasis;
    } else {
        return &StochasticRadiosityBasisState::activeState().basis[McradP::numberOfVertices(elem) == 3 ? ET_TRIANGLE : ET_QUAD][StochasticRelaxation::activeState().approximationOrderType];
    }
}

/**
Allocates memory for radiance coefficients
*/
void
Coefficientsmcrad::allocCoefficients(StochasticRadiosityElement *elem) {
    Coefficientsmcrad::disposeCoefficients(elem);
    elem->basis = actualBasis(elem);
    elem->setRadiance(new ColorRgbMutable[elem->basis->size]);
    elem->setUnShotRadiance(new ColorRgbMutable[elem->basis->size]);
    elem->setReceivedRadiance(new ColorRgbMutable[elem->basis->size]);
}

/**
Re-allocates memory for radiance coefficients if
the currently desired approximation order is not the same
as the approximation order for which the element has
been initialised before
*/
void
Coefficientsmcrad::reAllocCoefficients(StochasticRadiosityElement *elem) {
    if ( elem != NULL && elem->basis != Coefficientsmcrad::actualBasis(elem) ) {
        Coefficientsmcrad::allocCoefficients(elem);
    }
}

#endif
