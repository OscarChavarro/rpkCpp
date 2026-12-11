#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinState.h"

int Interaction::totalInteractions = 0;
int Interaction::ccInteractions = 0;
int Interaction::csInteractions = 0;
int Interaction::scInteractions = 0;
int Interaction::ssInteractions = 0;

Interaction::Interaction(): table(nullptr), row(-1) {
}

void
Interaction::setReceiverElement(GalerkinElement *element) {
    table->setReceiver(row, element == nullptr ? -1 : element->getNumber());
}

void
Interaction::setSourceElement(GalerkinElement *element) {
    table->setSource(row, element == nullptr ? -1 : element->getNumber());
}

Interaction *
Interaction::create(
    const GalerkinState *galerkinState,
    GalerkinElement *inReceiverElement,
    GalerkinElement *inSourceElement,
    const double *inK,
    double inDeltaK,
    unsigned char inNumberOfBasisFunctionsOnReceiver,
    unsigned char inNumberOfBasisFunctionsOnSource,
    unsigned char inNumberOfReceiverCubaturePositions,
    unsigned char inVisibility)
{
    GalerkinLinkTable *links = galerkinState->getLinks();
    const int size = inNumberOfBasisFunctionsOnReceiver * inNumberOfBasisFunctionsOnSource;
    if ( size > links->getCoefficientsPerLink() ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "create", "More coupling coefficients than the link table holds");
    }
    if ( inNumberOfReceiverCubaturePositions > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    Interaction *newInteraction = links->allocate();
    newInteraction->setReceiverElement(inReceiverElement);
    newInteraction->setSourceElement(inSourceElement);
    newInteraction->setNumberOfBasisFunctionsOnReceiver(inNumberOfBasisFunctionsOnReceiver);
    newInteraction->setNumberOfBasisFunctionsOnSource(inNumberOfBasisFunctionsOnSource);
    newInteraction->setNumberOfReceiverCubaturePositions(inNumberOfReceiverCubaturePositions);
    newInteraction->setVisibility(inVisibility);
    double *K = newInteraction->getK();
    for ( int i = 0; i < size; i++ ) {
        K[i] = inK[i];
    }
    newInteraction->setDeltaK(inDeltaK);
    countCreated(newInteraction);
    return newInteraction;
}

Interaction *
Interaction::createWork(const GalerkinState *galerkinState) {
    return galerkinState->getLinks()->allocate();
}

void
Interaction::releaseWork(Interaction *interaction) {
    interaction->table->release(interaction);
}

void
Interaction::release(Interaction *interaction) {
    interaction->table->release(interaction);
}

/**
Adds the interaction to the interaction counters
*/
void
Interaction::countCreated(const Interaction *interaction) {
    totalInteractions++;
    if ( interaction->getReceiverElement()->isCluster() ) {
        if ( interaction->getSourceElement()->isCluster() ) {
            ccInteractions++;
        } else {
            scInteractions++;
        }
    } else {
        if ( interaction->getSourceElement()->isCluster() ) {
            csInteractions++;
        } else {
            ssInteractions++;
        }
    }
}

/**
A new row of the table of the interaction with the same data
*/
Interaction *
Interaction::allocateLike(const Interaction *interaction) {
    if ( interaction->getNumberOfReceiverCubaturePositions() > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    Interaction *newInteraction = interaction->table->allocate();
    GalerkinLinkTable *links = interaction->table;
    links->setReceiver(newInteraction->row, links->getReceiver(interaction->row));
    links->setSource(newInteraction->row, links->getSource(interaction->row));
    newInteraction->setNumberOfBasisFunctionsOnReceiver(interaction->getNumberOfBasisFunctionsOnReceiver());
    newInteraction->setNumberOfBasisFunctionsOnSource(interaction->getNumberOfBasisFunctionsOnSource());
    newInteraction->setNumberOfReceiverCubaturePositions(interaction->getNumberOfReceiverCubaturePositions());
    newInteraction->setVisibility(interaction->getVisibility());
    const int size = interaction->getNumberOfBasisFunctionsOnReceiver() * interaction->getNumberOfBasisFunctionsOnSource();
    const double *K = interaction->getK();
    double *newK = newInteraction->getK();
    for ( int i = 0; i < size; i++ ) {
        newK[i] = K[i];
    }
    newInteraction->setDeltaK(interaction->getDeltaK());
    return newInteraction;
}

/**
Same as interactionDuplicate, but the copy is not counted: for threads that
create interactions which a single thread counts later (countCreated)
*/
Interaction *
Interaction::uncountedDuplicate(const Interaction *interaction) {
    return allocateLike(interaction);
}

int
Interaction::getNumberOfInteractions() {
    return totalInteractions;
}

int
Interaction::getNumberOfClusterToClusterInteractions() {
    return ccInteractions;
}

int
Interaction::getNumberOfClusterToSurfaceInteractions() {
    return csInteractions;
}

int
Interaction::getNumberOfSurfaceToClusterInteractions() {
    return scInteractions;
}

int
Interaction::getNumberOfSurfaceToSurfaceInteractions() {
    return ssInteractions;
}

Interaction *
Interaction::interactionDuplicate(const Interaction *interaction) {
    Interaction *newInteraction = allocateLike(interaction);
    countCreated(newInteraction);
    return newInteraction;
}

void
Interaction::interactionDestroy(Interaction *interaction) {
    Interaction::totalInteractions--;
    if ( interaction->getReceiverElement()->isCluster() ) {
        if ( interaction->getSourceElement()->isCluster() ) {
            Interaction::ccInteractions--;
        } else {
            Interaction::scInteractions--;
        }
    } else {
        if ( interaction->getSourceElement()->isCluster() ) {
            Interaction::csInteractions--;
        } else {
            Interaction::ssInteractions--;
        }
    }
    interaction->table->release(interaction);
}
