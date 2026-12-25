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

    /// BORROW: link table that owns this handle; outlives it; never deleted here.
    GalerkinLinkTable *tableRef;
    int row;

    /// BORROW: `interactionRef`: valid during the call; never deleted here.
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    static Interaction *allocateLike(const Interaction *interactionRef);

    // Not copyable: declared, not defined
    Interaction(const Interaction &);
    Interaction &operator=(const Interaction &);

  public:
    /** A handle without row; the table attaches its handles to their rows */
    Interaction();

    /// BORROW: `inTableRef`: kept in attribute `tableRef` (see its owner); never deleted here.
    void attach(GalerkinLinkTable *inTableRef, int inRow);

    /// BORROW (return): attribute `tableRef`; never deleted by the caller.
    GalerkinLinkTable *getTable() const;
    int getRow() const;

    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *getReceiverElement() const;
    /// BORROW: `elementRef`: valid during the call; never deleted here.
    void setReceiverElement(GalerkinElement *elementRef);
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *getSourceElement() const;
    /// BORROW: `elementRef`: valid during the call; never deleted here.
    void setSourceElement(GalerkinElement *elementRef);

    /**
    Coupling coefficients, stored top to bottom, left to right: the
    coefficients of the row (getCoefficientsPerLink of the table)
    */
    /// BORROW (return): result of `GalerkinLinkTable::getCoefficients`; never deleted by the
    /// caller.
    double *getK();
    /// BORROW (return): result of `GalerkinLinkTable::getCoefficients`; never deleted by the
    /// caller.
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
    /// BORROW: `galerkinStateRef`, `inReceiverElementRef`, `inSourceElementRef`, `inKRef`: valid
    /// during the call; never deleted here.
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    static Interaction *create(
        const GalerkinState *galerkinStateRef,
        GalerkinElement *inReceiverElementRef,
        GalerkinElement *inSourceElementRef,
        const double *inKRef,
        double inDeltaK,
        unsigned char iNumOBasisFnctnORecv,
        unsigned char iNumOBasisFnctnOSrc,
        unsigned char iNumORecvCbtrPstns,
        unsigned char inVisibility);

    /**
    A cleared row of the link table of the state, not counted, for a link
    under construction; give it back with releaseWork
    */
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    static Interaction *createWork(const GalerkinState *galerkinStateRef);
    /// BORROW: `interactionRef`: valid during the call; never deleted here.
    static void releaseWork(Interaction *interactionRef);

    /** Uncounts the link and gives back its row */
    /// BORROW: `interactionRef`: valid during the call; never deleted here.
    static void interactionDestroy(Interaction *interactionRef);
    /** Gives back the row of a link without uncounting it (destruction of the hierarchy) */
    /// BORROW: `interactionRef`: valid during the call; never deleted here.
    static void release(Interaction *interactionRef);
    /// BORROW: `interactionRef`: valid during the call; never deleted here.
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    static Interaction *interactionDuplicate(const Interaction *interactionRef);
    /// BORROW: `interactionRef`: valid during the call; never deleted here.
    static void countCreated(const Interaction *interactionRef);
};

inline void
Interaction::attach(GalerkinLinkTable *inTableRef, int inRow) {
    tableRef = inTableRef;
    row = inRow;
}

inline GalerkinLinkTable *
Interaction::getTable() const {
    return tableRef;
}

inline int
Interaction::getRow() const {
    return row;
}

inline GalerkinElement *
Interaction::getReceiverElement() const {
    const int number = tableRef->getReceiver(row);
    return number < 0 ? (GalerkinElement *)NULL : tableRef->getElements()->getElement(number);
}

inline GalerkinElement *
Interaction::getSourceElement() const {
    const int number = tableRef->getSource(row);
    return number < 0 ? (GalerkinElement *)NULL : tableRef->getElements()->getElement(number);
}

inline double *
Interaction::getK() {
    return tableRef->getCoefficients(row);
}

inline const double *
Interaction::getK() const {
    return tableRef->getCoefficients(row);
}

inline double
Interaction::getDeltaK() const {
    return tableRef->getDeltaK(row);
}

inline void
Interaction::setDeltaK(double value) {
    tableRef->setDeltaK(row, value);
}

inline unsigned char
Interaction::getNumOBasisFnctnORecv() const {
    return tableRef->getReceiverBasisSize(row);
}

inline void
Interaction::setNumOBasisFnctnORecv(unsigned char value) {
    tableRef->setReceiverBasisSize(row, value);
}

inline unsigned char
Interaction::getNumOBasisFnctnOSrc() const {
    return tableRef->getSourceBasisSize(row);
}

inline void
Interaction::setNumOBasisFnctnOSrc(unsigned char value) {
    tableRef->setSourceBasisSize(row, value);
}

inline unsigned char
Interaction::getNumORecvCbtrPstns() const {
    return tableRef->getReceiverCubatureSize(row);
}

inline void
Interaction::setNumORecvCbtrPstns(unsigned char value) {
    tableRef->setReceiverCubatureSize(row, value);
}

inline unsigned char
Interaction::getVisibility() const {
    return tableRef->getVisibility(row);
}

inline void
Interaction::setVisibility(unsigned char value) {
    tableRef->setVisibility(row, value);
}

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#endif
