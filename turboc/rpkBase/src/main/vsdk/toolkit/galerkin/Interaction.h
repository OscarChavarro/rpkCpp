#ifndef __INTERACTION__
#define __INTERACTION__

#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/galerkin/GalerkinLinkTable.h"
#include "vsdk/toolkit/galerkin/GalerkinElementTable.h"

class GalerkinElement;
class GalerkinState;

/**
A link between two Galerkin elements: the handle of one row of the
GalerkinLinkTable of the solve, where its data lives (see that class). The
handles belong to the table: links are created with `create`,
`interactionDuplicate` or `createWork` and given back with
`interactionDestroy` or `releaseWork`, never copied by value.

Turbo C++ port note: the accessors of the basis and cubature counts carry
the port's 31 character names (`getNumOBasisFnctnORecv` for
`getNumberOfBasisFunctionsOnReceiver`, `getNumOBasisFnctnOSrc` for
`getNumberOfBasisFunctionsOnSource`, `getNumORecvCbtrPstns` for
`getNumberOfReceiverCubaturePositions`, and their setters), and
`uncountedDuplicate` is left out with the parallel Jacobi iteration.
*/
class Interaction {
  private:
    static int totalInteractions;
    static int ccInteractions;
    static int csInteractions;
    static int scInteractions;
    static int ssInteractions;

    GalerkinLinkTable *table;
    int row;

    static Interaction *allocateLike(const Interaction *interaction);

    Interaction(const Interaction &other);
    Interaction &operator=(const Interaction &other);

  public:
    /** A handle without row; the table attaches its handles to their rows */
    Interaction();

    void attach(GalerkinLinkTable *inTable, int inRow) {
        table = inTable;
        row = inRow;
    }

    GalerkinLinkTable *getTable() const { return table; }
    int getRow() const { return row; }

    GalerkinElement *getReceiverElement() const {
        const int number = table->getReceiver(row);
        return number < 0 ? (GalerkinElement *)NULL : table->getElements()->getElement(number);
    }
    void setReceiverElement(GalerkinElement *element);
    GalerkinElement *getSourceElement() const {
        const int number = table->getSource(row);
        return number < 0 ? (GalerkinElement *)NULL : table->getElements()->getElement(number);
    }
    void setSourceElement(GalerkinElement *element);

    /**
    Coupling coefficients, stored top to bottom, left to right: the
    coefficients of the row (getCoefficientsPerLink of the table)
    */
    double *getK() { return table->getCoefficients(row); }
    const double *getK() const { return table->getCoefficients(row); }

    double getDeltaK() const { return table->getDeltaK(row); }
    void setDeltaK(double value) { table->setDeltaK(row, value); }
    unsigned char getNumOBasisFnctnORecv() const { return table->getReceiverBasisSize(row); }
    void setNumOBasisFnctnORecv(unsigned char value) { table->setReceiverBasisSize(row, value); }
    unsigned char getNumOBasisFnctnOSrc() const { return table->getSourceBasisSize(row); }
    void setNumOBasisFnctnOSrc(unsigned char value) { table->setSourceBasisSize(row, value); }
    unsigned char getNumORecvCbtrPstns() const { return table->getReceiverCubatureSize(row); }
    void setNumORecvCbtrPstns(unsigned char value) { table->setReceiverCubatureSize(row, value); }
    /** 255 for full visibility, 0 for full occlusion */
    unsigned char getVisibility() const { return table->getVisibility(row); }
    void setVisibility(unsigned char value) { table->setVisibility(row, value); }

    static int getNumberOfInteractions();
    static int getNumOClustTClustInters();
    static int getNumOClustTSurfInters();
    static int getNumOSurfTClustInters();
    static int getNumOSurfTSurfInters();

    /** A new counted link in the link table of the state */
    static Interaction *create(
        const GalerkinState *galerkinState,
        GalerkinElement *inReceiverElement,
        GalerkinElement *inSourceElement,
        const double *inK,
        double inDeltaK,
        unsigned char iNumOBasisFnctnORecv,
        unsigned char iNumOBasisFnctnOSrc,
        unsigned char iNumORecvCbtrPstns,
        unsigned char inVisibility);

    /**
    A cleared row of the link table of the state, not counted, for a link
    under construction; give it back with releaseWork
    */
    static Interaction *createWork(const GalerkinState *galerkinState);
    static void releaseWork(Interaction *interaction);

    /** Uncounts the link and gives back its row */
    static void interactionDestroy(Interaction *interaction);
    /** Gives back the row of a link without uncounting it (destruction of the hierarchy) */
    static void release(Interaction *interaction);
    static Interaction *interactionDuplicate(const Interaction *interaction);
    static void countCreated(const Interaction *interaction);
};

#include "vsdk/toolkit/galerkin/GalerkinElement.h"
#endif
