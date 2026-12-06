/**
Galerkin finite elements: one structure for both surface and cluster elements
*/

#ifndef __GALERKIN_ELEMENT__
#define __GALERKIN_ELEMENT__

#include "java/lang/System.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/scene/Polygon.h"
#include "vsdk/toolkit/galerkin/GalerkinElementRenderMode.h"
#include "vsdk/toolkit/galerkin/Interaction.h"
#include "vsdk/toolkit/galerkin/GalerkinElementTable.h"
#include "vsdk/toolkit/galerkin/GalerkinLinkListTable.h"

class GalerkinState;

/**
The Galerkin radiosity specific data to be kept with every surface or
cluster element. A flag indicates whether a given element is a cluster or
surface elements. There are only a few differences between surface and cluster
elements: cluster elements always have a constant basis on them, they contain
a pointer to the RpkGeometry to which they are associated, while a surface element has
a pointer to the Patch to which is belongs, they have only irregular sub-elements, and no up trans

The element is the handle of one row of the GalerkinElementTable of its
state, where its Galerkin data lives (step 11.1d of
doc/typeScriptSharedMemoryAllocationPlan.md); the handle itself is created
with new and destroyed with delete, as before, so a `GalerkinElement *` is
stable. The handle keeps the data that cannot be a flat column yet: the
patch or geometry, the state, the up-transform and child pointers of
Element and the irregular sub-element list; its links are listed in the
GalerkinLinkListTable of the state (step 11.1e).

Turbo C++ port note: C++98 has no delegating constructors, so the
constructors share initializeCommon, which takes the reserved number, and
no `final`.
*/
class GalerkinElement: public Element {
  private:
    /**
    Position and orientation of the regular sub-elements is fully
    determined by the following transforms, that transform (u,v)
    parameters of a point on a sub-element to the (u',v') parameters
    of the same point on the parent element
    */

    static int numberOfElements;
    static int numberOfClusters;

    static const Matrix2x2 quadToParentTransformMatrix[4];
    static const Matrix2x2 triangleToParentTransformMatrix[4];

    void initializeCommon(GalerkinState *inGalerkinState, int inNumber);

    explicit GalerkinElement(GalerkinState *inGalerkinState, int inNumber);

    GalerkinElement(const GalerkinElement &other);
    GalerkinElement &operator=(const GalerkinElement &other);

    GalerkinElement *regularSubElementAtPoint(double *u, double *v);

    // What stays in the handle: pointers and variable-length data, which
    // cannot be columns of a flat (shareable) table yet
    Patch *patch; // The patch of a surface element (scene object)
    RpkGeometry *geometry; // The geometry of a cluster element (scene object)
    GalerkinState *galerkinState;
    GalerkinElementTable *table; // The element table of galerkinState, where the row lives
    int number; // The row of the element in the table
    GalerkinLinkListTable *linkLists; // The link list table of galerkinState, where the list of

  public:
    /** Number (row) of the element in the GalerkinElementTable of its state */
    int getNumber() const;

    explicit GalerkinElement(Patch *patch, GalerkinState *inGalerkinState);
    explicit GalerkinElement(RpkGeometry *inGeometry, GalerkinState *inGalerkinState);
    ~GalerkinElement();

    static int getNumberOfElements();
    static int getNumberOfClusters();
    static int getNumberOfSurfaceElements();
    static GalerkinElement *fromPatch(const GalerkinState *galerkinState, const Patch *patch);
    static void initializeBasis();
    static int renderMode(const RenderOptions *renderOptions);

    void regularSubDivide(double epsilon);
    GalerkinElement *regularLeafAtPoint(double *u, double *v);
    int vertices(Vector3Dd *p) const;
    int vertexRadiances(ColorRgb *radiances) const;
    AxisAlignedBoundingBox *bounds(AxisAlignedBoundingBox *boundingBox) const;
    Vector3Dd midPoint() const;
    void initPolygon(Polygon *polygon) const;
    void reAllocCoefficients();

    // Element data kept in the table
    const ColorRgbMutable &getEd() const;
    void setEd(const ColorRgbMutable &value);
    const ColorRgbMutable &getRd() const;
    void setRd(const ColorRgbMutable &value);
    /** Radiance coefficients (basis size of the element), in the table */
    ColorRgbMutable *getRadiance() const;
    ColorRgbMutable *getReceivedRadiance() const;
    /** Un-shot radiance coefficients, or NULL when the iteration method has none */
    ColorRgbMutable *getUnShotRadiance() const;
    /** The coefficients live in the table: these setters are an error */
    void setRadiance(ColorRgbMutable *value);
    void setReceivedRadiance(ColorRgbMutable *value);
    void setUnShotRadiance(ColorRgbMutable *value);
    double getArea() const;
    void setArea(double value);
    unsigned char getFlags() const;
    void setFlags(unsigned char value);
    /** Same as Element::isCluster, without the virtual call */
    bool isCluster() const;
    /** Sets the parent pointer and the parent number column */
    void setParent(Element *value);
    /** Sets the children pointers and the first regular child number column */
    void setRegularSubElements(Element **value);
    /** Number of the parent, or -1 */
    int getParentNumber() const;
    /** Number of the first of the four (consecutive) regular children, or -1 */
    int getFirstRegularChildNumber() const;

    // Galerkin data kept in the table
    double getPotential() const;
    void setPotential(double value);
    double getReceivedPotential() const;
    void setReceivedPotential(double value);
    double getUnShotPotential() const;
    void setUnShotPotential(double value);
    double getDirectPotential() const;
    void setDirectPotential(double value);
    /** Equal to area for a surface element or the area of the smallest surface element in a cluster */
    double getMinimumArea() const;
    void setMinimumArea(double value);
    /** Equivalent blocker size for multi-resolution visibility */
    double getBlockerSize() const;
    void setBlockerSize(double value);
    /** Number of patches in a cluster */
    int getNumberOfPatches() const;
    void setNumberOfPatches(int value);
    /** Rang nr of regular sub-element in parent */
    GalerkinElementRenderMode getChildNumber() const;
    void setChildNumber(GalerkinElementRenderMode value);
    /** Number of coefficients to represent radiance */
    char getBasisSize() const;
    void setBasisSize(char value);
    /** Number of coefficients effectively used (<=basis_size) */
    char getBasisUsed() const;
    void setBasisUsed(char value);

    // The links of the element: its list in the GalerkinLinkListTable of the
    // state, of rows of the link table of the state. The list is not data of
    // the handle: like the former getInteractions(), it can be changed through
    // a const element
    int getNumberOfInteractions() const;
    Interaction *getInteraction(int index) const;
    /** Appends the link to the list */
    void addInteraction(const Interaction *link) const;
    /** Replaces the link at the index */
    void setInteraction(int index, const Interaction *link) const;
    /** Removes the links from the index on */
    void truncateInteractions(int size) const;

    RpkGeometry *getGeometry() const;
    void setGeometry(RpkGeometry *value);
    GalerkinState *getGalerkinState() const;
    Patch *getPatch() const;

    void setPatch(Patch *inPatch);
};

inline int
GalerkinElement::getNumber() const {
    return number;
}

inline const ColorRgbMutable &
GalerkinElement::getEd() const {
    return table->getEd(number);
}

inline void
GalerkinElement::setEd(const ColorRgbMutable &value) {
    table->setEd(number, value);
}

inline const ColorRgbMutable &
GalerkinElement::getRd() const {
    return table->getRd(number);
}

inline void
GalerkinElement::setRd(const ColorRgbMutable &value) {
    table->setRd(number, value);
}

inline ColorRgbMutable *
GalerkinElement::getRadiance() const {
    return table->getRadiance(number);
}

inline ColorRgbMutable *
GalerkinElement::getReceivedRadiance() const {
    return table->getReceivedRadiance(number);
}

inline ColorRgbMutable *
GalerkinElement::getUnShotRadiance() const {
    return table->getUnShotRadiance(number);
}

inline double
GalerkinElement::getArea() const {
    return table->getArea(number);
}

inline void
GalerkinElement::setArea(double value) {
    table->setArea(number, value);
}

inline unsigned char
GalerkinElement::getFlags() const {
    return table->getFlags(number);
}

inline void
GalerkinElement::setFlags(unsigned char value) {
    table->setFlags(number, value);
}

inline bool
GalerkinElement::isCluster() const {
    return (table->getFlags(number) & IS_CLUSTER_MASK) != 0;
}

inline int
GalerkinElement::getParentNumber() const {
    return table->getParent(number);
}

inline int
GalerkinElement::getFirstRegularChildNumber() const {
    return table->getFirstRegularChild(number);
}

inline double
GalerkinElement::getPotential() const {
    return table->getPotential(number);
}

inline void
GalerkinElement::setPotential(double value) {
    table->setPotential(number, value);
}

inline double
GalerkinElement::getReceivedPotential() const {
    return table->getReceivedPotential(number);
}

inline void
GalerkinElement::setReceivedPotential(double value) {
    table->setReceivedPotential(number, value);
}

inline double
GalerkinElement::getUnShotPotential() const {
    return table->getUnShotPotential(number);
}

inline void
GalerkinElement::setUnShotPotential(double value) {
    table->setUnShotPotential(number, value);
}

inline double
GalerkinElement::getDirectPotential() const {
    return table->getDirectPotential(number);
}

inline void
GalerkinElement::setDirectPotential(double value) {
    table->setDirectPotential(number, value);
}

inline double
GalerkinElement::getMinimumArea() const {
    return table->getMinimumArea(number);
}

inline void
GalerkinElement::setMinimumArea(double value) {
    table->setMinimumArea(number, value);
}

inline double
GalerkinElement::getBlockerSize() const {
    return table->getBlockerSize(number);
}

inline void
GalerkinElement::setBlockerSize(double value) {
    table->setBlockerSize(number, value);
}

inline int
GalerkinElement::getNumberOfPatches() const {
    return table->getNumberOfPatches(number);
}

inline void
GalerkinElement::setNumberOfPatches(int value) {
    table->setNumberOfPatches(number, value);
}

inline GalerkinElementRenderMode
GalerkinElement::getChildNumber() const {
    return (GalerkinElementRenderMode)(table->getChildNumber(number));
}

inline void
GalerkinElement::setChildNumber(GalerkinElementRenderMode value) {
    table->setChildNumber(number, value);
}

inline char
GalerkinElement::getBasisSize() const {
    return table->getBasisSize(number);
}

inline void
GalerkinElement::setBasisSize(char value) {
    table->setBasisSize(number, value);
}

inline char
GalerkinElement::getBasisUsed() const {
    return table->getBasisUsed(number);
}

inline void
GalerkinElement::setBasisUsed(char value) {
    table->setBasisUsed(number, value);
}

inline int
GalerkinElement::getNumberOfInteractions() const {
    return linkLists->getSize(number);
}

inline void
GalerkinElement::addInteraction(const Interaction *link) const {
    linkLists->add(number, link->getRow());
}

inline void
GalerkinElement::setInteraction(int index, const Interaction *link) const {
    linkLists->set(number, index, link->getRow());
}

inline void
GalerkinElement::truncateInteractions(int size) const {
    linkLists->truncate(number, size);
}

inline RpkGeometry *
GalerkinElement::getGeometry() const {
    return geometry;
}

inline void
GalerkinElement::setGeometry(RpkGeometry *value) {
    geometry = value;
}

inline GalerkinState *
GalerkinElement::getGalerkinState() const {
    return galerkinState;
}

inline Patch *
GalerkinElement::getPatch() const {
    return patch;
}

inline void
GalerkinElement::setPatch(Patch *inPatch) {
    patch = inPatch;
}

#include "vsdk/toolkit/galerkin/GalerkinState.h"

#endif
