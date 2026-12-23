#ifndef __INTERACTION__
#define __INTERACTION__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElementTable.h"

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
    static int numberOfInteractions;
    static int numOClustTClustInters;
    static int numOClustTSurfInters;
    static int numOSurfTClustInters;
    static int numOSurfTSurfInters;

    GalerkinLinkTable *table;
    int row;

    static Interaction *allocateLike(const Interaction *interaction);

    // Not copyable: declared, not defined
    Interaction(const Interaction &);
    Interaction &operator=(const Interaction &);

  public:
    /** A handle without row; the table attaches its handles to their rows */
    Interaction();

    void attach(GalerkinLinkTable *inTable, int inRow);

    GalerkinLinkTable *getTable() const;
    int getRow() const;

    GalerkinElement *getReceiverElement() const;
    void setReceiverElement(GalerkinElement *element);
    GalerkinElement *getSourceElement() const;
    void setSourceElement(GalerkinElement *element);

    /**
    Coupling coefficients, stored top to bottom, left to right: the
    coefficients of the row (getCoefficientsPerLink of the table)
    */
    double *getK();
    const double *getK() const;

    double getDeltaK() const;
    void setDeltaK(double value);
    unsigned char getNumOBasisFnctnORecv() const;
    void setNumOBasisFnctnORecv(unsigned char value);
    unsigned char getNumOBasisFnctnOSrc() const;
    void setNumOBasisFnctnOSrc(unsigned char value);
    unsigned char getNumORecvCbtrPstns() const;
    void setNumORecvCbtrPstns(unsigned char value);
    /** 255 for full visibility, 0 for full occlusion */
    unsigned char getVisibility() const;
    void setVisibility(unsigned char value);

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

inline void
Interaction::attach(GalerkinLinkTable *inTable, int inRow) {
    table = inTable;
    row = inRow;
}

inline GalerkinLinkTable *
Interaction::getTable() const {
    return table;
}

inline int
Interaction::getRow() const {
    return row;
}

inline GalerkinElement *
Interaction::getReceiverElement() const {
    const int number = table->getReceiver(row);
    return number < 0 ? (GalerkinElement *)NULL : table->getElements()->getElement(number);
}

inline GalerkinElement *
Interaction::getSourceElement() const {
    const int number = table->getSource(row);
    return number < 0 ? (GalerkinElement *)NULL : table->getElements()->getElement(number);
}

inline double *
Interaction::getK() {
    return table->getCoefficients(row);
}

inline const double *
Interaction::getK() const {
    return table->getCoefficients(row);
}

inline double
Interaction::getDeltaK() const {
    return table->getDeltaK(row);
}

inline void
Interaction::setDeltaK(double value) {
    table->setDeltaK(row, value);
}

inline unsigned char
Interaction::getNumOBasisFnctnORecv() const {
    return table->getReceiverBasisSize(row);
}

inline void
Interaction::setNumOBasisFnctnORecv(unsigned char value) {
    table->setReceiverBasisSize(row, value);
}

inline unsigned char
Interaction::getNumOBasisFnctnOSrc() const {
    return table->getSourceBasisSize(row);
}

inline void
Interaction::setNumOBasisFnctnOSrc(unsigned char value) {
    table->setSourceBasisSize(row, value);
}

inline unsigned char
Interaction::getNumORecvCbtrPstns() const {
    return table->getReceiverCubatureSize(row);
}

inline void
Interaction::setNumORecvCbtrPstns(unsigned char value) {
    table->setReceiverCubatureSize(row, value);
}

inline unsigned char
Interaction::getVisibility() const {
    return table->getVisibility(row);
}

inline void
Interaction::setVisibility(unsigned char value) {
    table->setVisibility(row, value);
}

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#endif
