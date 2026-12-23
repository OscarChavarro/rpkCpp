/**
Galerkin finite elements: one structure for both surface and cluster elements
*/

#ifndef __GALERKIN_ELEMENT__
#define __GALERKIN_ELEMENT__

#include "java/lang/System.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix2x2.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftPolygon.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinElementRenderMode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElementFlags.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElementTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkListTable.h"

class GalerkinState;

/**
The Galerkin radiosity specific data to be kept with every surface or
cluster element. A flag indicates whether a given element is a cluster or
surface elements. There are only a few differences between surface and cluster
elements: cluster elements always have a constant basis on them, they hold
the index of the node of the GalerkinGeometryTable to which they are
associated, while a surface element holds the index of the face of the
GalerkinFaceTable to which it belongs, they have only irregular sub-elements,
and no up trans

The element is the handle of one row of the GalerkinElementTable of its
state, where its Galerkin data lives (step 11.1d of
doc/typeScriptSharedMemoryAllocationPlan.md); the handle itself is created
with new and destroyed with delete, as before, so a `GalerkinElement *` is
stable. The handle keeps the data that cannot be a flat column yet: the
face or node index, the state, the id, the up-transform, the parent and
child pointers and the irregular sub-element list. The list of its links lives in the
GalerkinLinkListTable of the state (step 11.1e).
*/
class GalerkinElement {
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

    explicit GalerkinElement(GalerkinState *inGalerkinState, int inNumber);

    GalerkinElement *regularSubElementAtPoint(double *u, double *v);
    void initTopLevel(int inFaceIndex);
    void initCluster(int inNode);

    // What stays in the handle: pointers and variable-length data, which
    // cannot be columns of a flat (shareable) table yet
    int faceIndex; // The face of a surface element in the face table of the state, -1 for a cluster
    int node; // The node of a cluster element in the geometry table of the state, -1 for a surface element
    GalerkinState *galerkinState;
    GalerkinElementTable *table; // The element table of galerkinState, where the row lives
    int number; // The row of the element in the table
    GalerkinLinkListTable *linkLists; // The link list table of galerkinState, where the list of
    int id; // Unique id of the element, from 1
    GalerkinElement *parent; // Parent element in the hierarchy, or nullptr
    // The four regular sub-elements of a surface element (triangles and
    // quadrilaterals are subdivided in four), or nullptr when not subdivided
    GalerkinElement **regularSubElements;
    ArrayList<GalerkinElement *> *irregularSubElements; // Sub-elements of a cluster, or nullptr
    // Relates the (u, v) parameters of a regular sub-element to those of its
    // parent, nullptr for a top-level element
    const Matrix2x2 *transformToParent;

    // Not copyable: declared, not defined
    GalerkinElement(const GalerkinElement &);
    GalerkinElement &operator=(const GalerkinElement &);

  public:
    /** Number (row) of the element in the GalerkinElementTable of its state */
    int getNumber() const;

    /** Creates the top-level (surface) element of a face of the face table of the state */
    static GalerkinElement *createTopLevel(GalerkinState *inGalerkinState, int inFaceIndex);
    /**
    Creates the cluster element of a node of the geometry table of the state;
    its area still needs to be determined
    */
    static GalerkinElement *createCluster(GalerkinState *inGalerkinState, int inNode);
    ~GalerkinElement();

    static int getNumberOfElements();
    static int getNumberOfClusters();
    static int getNumberOfSurfaceElements();
    /** The top-level element of a face; a missing element is a fatal error */
    static GalerkinElement *fromFaceIndex(const GalerkinState *galerkinState, int faceIndex);
    static void initializeBasis();

    void regularSubDivide(double epsilon);
    GalerkinElement *regularLeafAtPoint(double *u, double *v);
    int vertices(Vector3Dd *p) const;
    int vertexRadiances(ColorRgb *radiances) const;
    AxisAlignedBoundingBox *bounds(AxisAlignedBoundingBox *boundingBox) const;
    Vector3Dd midPoint() const;
    void initPolygon(ShaftPolygon *polygon) const;
    void reAllocCoefficients();

    // Element data kept in the table
    const ColorRgb &getEd() const;
    void setEd(const ColorRgb &value);
    const ColorRgb &getRd() const;
    void setRd(const ColorRgb &value);
    /** Radiance coefficients (basis size of the element), in the table */
    ColorRgb *getRadiance() const;
    ColorRgb *getReceivedRadiance() const;
    /** Un-shot radiance coefficients, or nullptr when the iteration method has none */
    ColorRgb *getUnShotRadiance() const;
    double getArea() const;
    void setArea(double value);
    unsigned char getFlags() const;
    void setFlags(unsigned char value);
    BOOLEAN isCluster() const;
    int getId() const;
    void setId(int value);
    GalerkinElement *getParent() const;
    /** Sets the parent pointer and the parent number column */
    void setParent(GalerkinElement *value);
    GalerkinElement **getRegularSubElements() const;
    /** Sets the children pointers and the first regular child number column */
    void setRegularSubElements(GalerkinElement **value);
    ArrayList<GalerkinElement *> *getIrregularSubElements() const;
    void setIrregularSubElements(ArrayList<GalerkinElement *> *value);
    const Matrix2x2 *getTransformToParent() const;
    void setTransformToParent(const Matrix2x2 *value);
    /**
    The transform from the (u, v) parameters of the element to those of its
    top-level element, composed into transform, which is returned; nullptr
    (and transform untouched) for a top-level element
    */
    Matrix2x2 *topTransform(Matrix2x2 *transform) const;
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

    GalerkinState *getGalerkinState() const;
    /** The face of a surface element in the face table of the state, -1 for a cluster */
    int getFaceIndex() const;
    /** The geometry of the face of a surface element (its row of the face table) */
    const PlanarFace &getFace() const;
    /** The node of a cluster element in the geometry table of the state, -1 for a surface element */
    int getNode() const;
    /** The bounding box of the node of a cluster element */
    const AxisAlignedBoundingBox &getClusterBounds() const;
};

inline int
GalerkinElement::getNumber() const {
    return number;
}

inline const ColorRgb &
GalerkinElement::getEd() const {
    return table->getEd(number);
}

inline void
GalerkinElement::setEd(const ColorRgb &value) {
    table->setEd(number, value);
}

inline const ColorRgb &
GalerkinElement::getRd() const {
    return table->getRd(number);
}

inline void
GalerkinElement::setRd(const ColorRgb &value) {
    table->setRd(number, value);
}

inline ColorRgb *
GalerkinElement::getRadiance() const {
    return table->getRadiance(number);
}

inline ColorRgb *
GalerkinElement::getReceivedRadiance() const {
    return table->getReceivedRadiance(number);
}

inline ColorRgb *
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

inline BOOLEAN
GalerkinElement::isCluster() const {
    return (table->getFlags(number) & GalerkinElementFlags::IS_CLUSTER_MASK) != 0;
}

inline int
GalerkinElement::getId() const {
    return id;
}

inline void
GalerkinElement::setId(const int value) {
    id = value;
}

inline GalerkinElement *
GalerkinElement::getParent() const {
    return parent;
}

inline GalerkinElement **
GalerkinElement::getRegularSubElements() const {
    return regularSubElements;
}

inline ArrayList<GalerkinElement *> *
GalerkinElement::getIrregularSubElements() const {
    return irregularSubElements;
}

inline void
GalerkinElement::setIrregularSubElements(ArrayList<GalerkinElement *> *value) {
    irregularSubElements = value;
}

inline const Matrix2x2 *
GalerkinElement::getTransformToParent() const {
    return transformToParent;
}

inline void
GalerkinElement::setTransformToParent(const Matrix2x2 *value) {
    transformToParent = value;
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
    return ((GalerkinElementRenderMode)(table->getChildNumber(number)));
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

inline GalerkinState *
GalerkinElement::getGalerkinState() const {
    return galerkinState;
}

inline int
GalerkinElement::getFaceIndex() const {
    return faceIndex;
}

inline int
GalerkinElement::getNode() const {
    return node;
}

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

#endif
