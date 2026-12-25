#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

int Interaction::numberOfInteractions = 0;
int Interaction::numOClustTClustInters = 0;
int Interaction::numOClustTSurfInters = 0;
int Interaction::numOSurfTClustInters = 0;
int Interaction::numOSurfTSurfInters = 0;

Interaction::Interaction(): tableRef(NULL), row(-1) {
}

void
Interaction::setReceiverElement(GalerkinElement *elementRef) {
    tableRef->setReceiver(row, elementRef == NULL ? -1 : elementRef->getNumber());
}

void
Interaction::setSourceElement(GalerkinElement *elementRef) {
    tableRef->setSource(row, elementRef == NULL ? -1 : elementRef->getNumber());
}

Interaction *
Interaction::create(
    const GalerkinState *galerkinStateRef,
    GalerkinElement *inReceiverElementRef,
    GalerkinElement *inSourceElementRef,
    const double *inKRef,
    double inDeltaK,
    unsigned char iNumOBasisFnctnORecv,
    unsigned char iNumOBasisFnctnOSrc,
    unsigned char iNumORecvCbtrPstns,
    unsigned char inVisibility)
{
    /// BORROW: result of `GalerkinState::getLinks`; valid in this function; never deleted here.
    GalerkinLinkTable *linksRef = galerkinStateRef->getLinks();
    const int size = iNumOBasisFnctnORecv * iNumOBasisFnctnOSrc;
    if ( size > linksRef->getCoefficientsPerLink() ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "create", "More coupling coefficients than the link table holds");
    }
    if ( iNumORecvCbtrPstns > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    /// BORROW: result of `GalerkinLinkTable::allocate`; valid in this function; never deleted here.
    Interaction *newInteractionRef = linksRef->allocate();
    newInteractionRef->setReceiverElement(inReceiverElementRef);
    newInteractionRef->setSourceElement(inSourceElementRef);
    newInteractionRef->setNumOBasisFnctnORecv(iNumOBasisFnctnORecv);
    newInteractionRef->setNumOBasisFnctnOSrc(iNumOBasisFnctnOSrc);
    newInteractionRef->setNumORecvCbtrPstns(iNumORecvCbtrPstns);
    newInteractionRef->setVisibility(inVisibility);
    /// BORROW: result of `Interaction::getK`; valid in this function; never deleted here.
    double *K_REF = newInteractionRef->getK();
    for ( int i = 0; i < size; i++ ) {
        K_REF[i] = inKRef[i];
    }
    newInteractionRef->setDeltaK(inDeltaK);
    countCreated(newInteractionRef);
    return newInteractionRef;
}

Interaction *
Interaction::createWork(const GalerkinState *galerkinStateRef) {
    return galerkinStateRef->getLinks()->allocate();
}

void
Interaction::releaseWork(Interaction *interactionRef) {
    interactionRef->tableRef->release(interactionRef);
}

void
Interaction::release(Interaction *interactionRef) {
    interactionRef->tableRef->release(interactionRef);
}

/**
Adds the interaction to the interaction counters
*/
void
Interaction::countCreated(const Interaction *interactionRef) {
    numberOfInteractions++;
    if ( interactionRef->getReceiverElement()->isCluster() ) {
        if ( interactionRef->getSourceElement()->isCluster() ) {
            numOClustTClustInters++;
        } else {
            numOSurfTClustInters++;
        }
    } else {
        if ( interactionRef->getSourceElement()->isCluster() ) {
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
Interaction::allocateLike(const Interaction *interactionRef) {
    if ( interactionRef->getNumORecvCbtrPstns() > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    /// BORROW: result of `GalerkinLinkTable::allocate`; valid in this function; never deleted here.
    Interaction *newInteractionRef = interactionRef->tableRef->allocate();
    /// BORROW: `tableRef`; valid in this function; never deleted here.
    GalerkinLinkTable *linksRef = interactionRef->tableRef;
    linksRef->setReceiver(newInteractionRef->row, linksRef->getReceiver(interactionRef->row));
    linksRef->setSource(newInteractionRef->row, linksRef->getSource(interactionRef->row));
    newInteractionRef->setNumOBasisFnctnORecv(interactionRef->getNumOBasisFnctnORecv());
    newInteractionRef->setNumOBasisFnctnOSrc(interactionRef->getNumOBasisFnctnOSrc());
    newInteractionRef->setNumORecvCbtrPstns(interactionRef->getNumORecvCbtrPstns());
    newInteractionRef->setVisibility(interactionRef->getVisibility());
    const int size = interactionRef->getNumOBasisFnctnORecv() * interactionRef->getNumOBasisFnctnOSrc();
    /// BORROW: result of `Interaction::getK`; valid in this function; never deleted here.
    const double *K_REF = interactionRef->getK();
    /// BORROW: result of `Interaction::getK`; valid in this function; never deleted here.
    double *newKRef = newInteractionRef->getK();
    for ( int i = 0; i < size; i++ ) {
        newKRef[i] = K_REF[i];
    }
    newInteractionRef->setDeltaK(interactionRef->getDeltaK());
    return newInteractionRef;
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
Interaction::interactionDuplicate(const Interaction *interactionRef) {
    /// BORROW: result of `Interaction::allocateLike`; valid in this function; never deleted here.
    Interaction *newInteractionRef = allocateLike(interactionRef);
    countCreated(newInteractionRef);
    return newInteractionRef;
}

void
Interaction::interactionDestroy(Interaction *interactionRef) {
    Interaction::numberOfInteractions--;
    if ( interactionRef->getReceiverElement()->isCluster() ) {
        if ( interactionRef->getSourceElement()->isCluster() ) {
            Interaction::numOClustTClustInters--;
        } else {
            Interaction::numOSurfTClustInters--;
        }
    } else {
        if ( interactionRef->getSourceElement()->isCluster() ) {
            Interaction::numOClustTSurfInters--;
        } else {
            Interaction::numOSurfTSurfInters--;
        }
    }
    interactionRef->tableRef->release(interactionRef);
}
