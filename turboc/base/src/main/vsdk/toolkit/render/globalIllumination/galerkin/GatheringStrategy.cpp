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
GatheringStrategy::pushPullPotential(GalerkinElement *element, double down, const GalerkinDirectPotentials *directPotentials) {
    down += element->getReceivedPotential() / element->getArea();
    element->setReceivedPotential(0.0);

    double up = 0.0;

    if ( element->getRegularSubElements() == NULL && element->getIrregularSubElements() == NULL ) {
        up = down + directPotentials->get(element->getFaceIndex());
    }

    if ( element->getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++ ) {
            up += 0.25 * GatheringStrategy::pushPullPotential(((GalerkinElement *)(element->getRegularSubElements()[i])), down, directPotentials);
        }
    }

    if ( element->getIrregularSubElements() != NULL ) {
        for ( int i = 0; element->getIrregularSubElements() != NULL && i < element->getIrregularSubElements()->size(); i++ ) {
            GalerkinElement *subElement = ((GalerkinElement *)(element->getIrregularSubElements()->get(i)));
            if ( !element->isCluster() ) {
                // Don't push to irregular surface sub-elements
                down = 0.0;
            }
            up += subElement->getArea() / element->getArea() * GatheringStrategy::pushPullPotential(subElement, down, directPotentials);
        }
    }

    element->setPotential(up);
    return element->getPotential();
}
