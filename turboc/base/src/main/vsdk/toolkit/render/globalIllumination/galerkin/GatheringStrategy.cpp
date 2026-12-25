#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringStrategy.h"

GatheringStrategy::GatheringStrategy() {
}

GatheringStrategy::~GatheringStrategy() {
}

/**
Makes the representation of potential consistent after an iteration
(potential is always propagated using Jacobi iterations)
*/
double
GatheringStrategy::pushPullPotential(GalerkinElement *elementRef, double down, const GalerkinDirectPotentials *directPotentialsRef) {
    down += elementRef->getReceivedPotential() / elementRef->getArea();
    elementRef->setReceivedPotential(0.0);

    double up = 0.0;

    if ( elementRef->getRegularSubElements() == NULL && elementRef->getIrregularSubElements() == NULL ) {
        up = down + directPotentialsRef->get(elementRef->getFaceIndex());
    }

    if ( elementRef->getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++ ) {
            up += 0.25 * GatheringStrategy::pushPullPotential(((GalerkinElement *)(elementRef->getRegularSubElements()[i])), down, directPotentialsRef);
        }
    }

    if ( elementRef->getIrregularSubElements() != NULL ) {
        for ( int i = 0; elementRef->getIrregularSubElements() != NULL && i < elementRef->getIrregularSubElements()->size(); i++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            GalerkinElement *subElementRef = ((GalerkinElement *)(elementRef->getIrregularSubElements()->get(i)));
            if ( !elementRef->isCluster() ) {
                // Don't push to irregular surface sub-elements
                down = 0.0;
            }
            up += subElementRef->getArea() / elementRef->getArea() * GatheringStrategy::pushPullPotential(subElementRef, down, directPotentialsRef);
        }
    }

    elementRef->setPotential(up);
    return elementRef->getPotential();
}
