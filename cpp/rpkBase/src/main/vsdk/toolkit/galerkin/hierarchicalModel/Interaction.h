#ifndef __INTERACTION__
#define __INTERACTION__

#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinLinkTable.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElementTable.h"

class GalerkinElement;
class GalerkinState;

/**
A link between two Galerkin elements: the handle of one row of the
GalerkinLinkTable of the solve, where its data lives (see that class). The
handles belong to the table: links are created with `create`,
`interactionDuplicate`, `uncountedDuplicate` or `createWork` and given
back with `interactionDestroy` or `releaseWork`, never copied by value.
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
    unsigned char getNumberOfBasisFunctionsOnReceiver() const;
    void setNumberOfBasisFunctionsOnReceiver(unsigned char value);
    unsigned char getNumberOfBasisFunctionsOnSource() const;
    void setNumberOfBasisFunctionsOnSource(unsigned char value);
    unsigned char getNumberOfReceiverCubaturePositions() const;
    void setNumberOfReceiverCubaturePositions(unsigned char value);
    /** 255 for full visibility, 0 for full occlusion */
    unsigned char getVisibility() const;
    void setVisibility(unsigned char value);

    static int getNumberOfInteractions();
    static int getNumberOfClusterToClusterInteractions();
    static int getNumberOfClusterToSurfaceInteractions();
    static int getNumberOfSurfaceToClusterInteractions();
    static int getNumberOfSurfaceToSurfaceInteractions();

    /** A new counted link in the link table of the state */
    static Interaction *create(
        const GalerkinState *galerkinState,
        GalerkinElement *inReceiverElement,
        GalerkinElement *inSourceElement,
        const double *inK,
        double inDeltaK,
        unsigned char inNumberOfBasisFunctionsOnReceiver,
        unsigned char inNumberOfBasisFunctionsOnSource,
        unsigned char inNumberOfReceiverCubaturePositions,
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
    static Interaction *uncountedDuplicate(const Interaction *interaction);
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
    return number < 0 ? nullptr : table->getElements()->getElement(number);
}

inline GalerkinElement *
Interaction::getSourceElement() const {
    const int number = table->getSource(row);
    return number < 0 ? nullptr : table->getElements()->getElement(number);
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
Interaction::getNumberOfBasisFunctionsOnReceiver() const {
    return table->getReceiverBasisSize(row);
}

inline void
Interaction::setNumberOfBasisFunctionsOnReceiver(unsigned char value) {
    table->setReceiverBasisSize(row, value);
}

inline unsigned char
Interaction::getNumberOfBasisFunctionsOnSource() const {
    return table->getSourceBasisSize(row);
}

inline void
Interaction::setNumberOfBasisFunctionsOnSource(unsigned char value) {
    table->setSourceBasisSize(row, value);
}

inline unsigned char
Interaction::getNumberOfReceiverCubaturePositions() const {
    return table->getReceiverCubatureSize(row);
}

inline void
Interaction::setNumberOfReceiverCubaturePositions(unsigned char value) {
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

#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#endif
