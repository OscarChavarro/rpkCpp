#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

int Interaction::numberOfInteractions = 0;
int Interaction::numOClustTClustInters = 0;
int Interaction::numOClustTSurfInters = 0;
int Interaction::numOSurfTClustInters = 0;
int Interaction::numOSurfTSurfInters = 0;

Interaction::Interaction(): table(NULL), row(-1) {
}

void
Interaction::setReceiverElement(GalerkinElement *element) {
    table->setReceiver(row, element == NULL ? -1 : element->getNumber());
}

void
Interaction::setSourceElement(GalerkinElement *element) {
    table->setSource(row, element == NULL ? -1 : element->getNumber());
}

Interaction *
Interaction::create(
    const GalerkinState *galerkinState,
    GalerkinElement *inReceiverElement,
    GalerkinElement *inSourceElement,
    const double *inK,
    double inDeltaK,
    unsigned char iNumOBasisFnctnORecv,
    unsigned char iNumOBasisFnctnOSrc,
    unsigned char iNumORecvCbtrPstns,
    unsigned char inVisibility)
{
    GalerkinLinkTable *links = galerkinState->getLinks();
    const int size = iNumOBasisFnctnORecv * iNumOBasisFnctnOSrc;
    if ( size > links->getCoefficientsPerLink() ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "create", "More coupling coefficients than the link table holds");
    }
    if ( iNumORecvCbtrPstns > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    Interaction *newInteraction = links->allocate();
    newInteraction->setReceiverElement(inReceiverElement);
    newInteraction->setSourceElement(inSourceElement);
    newInteraction->setNumOBasisFnctnORecv(iNumOBasisFnctnORecv);
    newInteraction->setNumOBasisFnctnOSrc(iNumOBasisFnctnOSrc);
    newInteraction->setNumORecvCbtrPstns(iNumORecvCbtrPstns);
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
    numberOfInteractions++;
    if ( interaction->getReceiverElement()->isCluster() ) {
        if ( interaction->getSourceElement()->isCluster() ) {
            numOClustTClustInters++;
        } else {
            numOSurfTClustInters++;
        }
    } else {
        if ( interaction->getSourceElement()->isCluster() ) {
            numOClustTSurfInters++;
        } else {
            numOSurfTSurfInters++;
        }
    }
}

/**
A new row of the table of the interaction with the same data
*/
Interaction *
Interaction::allocateLike(const Interaction *interaction) {
    if ( interaction->getNumORecvCbtrPstns() > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    Interaction *newInteraction = interaction->table->allocate();
    GalerkinLinkTable *links = interaction->table;
    links->setReceiver(newInteraction->row, links->getReceiver(interaction->row));
    links->setSource(newInteraction->row, links->getSource(interaction->row));
    newInteraction->setNumOBasisFnctnORecv(interaction->getNumOBasisFnctnORecv());
    newInteraction->setNumOBasisFnctnOSrc(interaction->getNumOBasisFnctnOSrc());
    newInteraction->setNumORecvCbtrPstns(interaction->getNumORecvCbtrPstns());
    newInteraction->setVisibility(interaction->getVisibility());
    const int size = interaction->getNumOBasisFnctnORecv() * interaction->getNumOBasisFnctnOSrc();
    const double *K = interaction->getK();
    double *newK = newInteraction->getK();
    for ( int i = 0; i < size; i++ ) {
        newK[i] = K[i];
    }
    newInteraction->setDeltaK(interaction->getDeltaK());
    return newInteraction;
}

int
Interaction::getNumberOfInteractions() {
    return numberOfInteractions;
}

int
Interaction::getNumOClustTClustInters() {
    return numOClustTClustInters;
}

int
Interaction::getNumOClustTSurfInters() {
    return numOClustTSurfInters;
}

int
Interaction::getNumOSurfTClustInters() {
    return numOSurfTClustInters;
}

int
Interaction::getNumOSurfTSurfInters() {
    return numOSurfTSurfInters;
}

Interaction *
Interaction::interactionDuplicate(const Interaction *interaction) {
    Interaction *newInteraction = allocateLike(interaction);
    countCreated(newInteraction);
    return newInteraction;
}

void
Interaction::interactionDestroy(Interaction *interaction) {
    Interaction::numberOfInteractions--;
    if ( interaction->getReceiverElement()->isCluster() ) {
        if ( interaction->getSourceElement()->isCluster() ) {
            Interaction::numOClustTClustInters--;
        } else {
            Interaction::numOSurfTClustInters--;
        }
    } else {
        if ( interaction->getSourceElement()->isCluster() ) {
            Interaction::numOClustTSurfInters--;
        } else {
            Interaction::numOSurfTSurfInters--;
        }
    }
    interaction->table->release(interaction);
}
