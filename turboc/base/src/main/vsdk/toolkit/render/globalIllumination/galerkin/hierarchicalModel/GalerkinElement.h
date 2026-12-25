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

    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    explicit GalerkinElement(GalerkinState *inGalerkinStateRef, int inNumber);

    /// BORROW: `uRef`, `vRef`: valid during the call; never deleted here.
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *regularSubElementAtPoint(double *uRef, double *vRef);
    void initTopLevel(int inFaceIndex);
    void initCluster(int inNode);

    // What stays in the handle: pointers and variable-length data, which
    // cannot be columns of a flat (shareable) table yet
    int faceIndex; // The face of a surface element in the face table of the state, -1 for a cluster
    int node; // The node of a cluster element in the geometry table of the state, -1 for a surface element
    /// BORROW: state of the solver; outlives its elements; never deleted here.
    GalerkinState *galerkinStateRef;
    /// BORROW: element table of the state; outlives its elements; never deleted here.
    GalerkinElementTable *tableRef; // The element table of galerkinState, where the row lives
    int number; // The row of the element in the table
    /// BORROW: link list table of the state; outlives its elements; never deleted here.
    GalerkinLinkListTable *linkListsRef; // The link list table of galerkinState, where the list of
    int id; // Unique id of the element, from 1
    /// ARENA: parent in the element or cluster tree of the solver, or null; never deleted here.
    GalerkinElement *parentRef; // Parent element in the hierarchy, or NULL
    // The four regular sub-elements of a surface element (triangles and
    // quadrilaterals are subdivided in four), or NULL when not subdivided
    /// OWN: array and its 4 elements; deleted in the destructor.
    GalerkinElement **regularSubElements;
    /// OWN: the list only, deleted in the destructor; its clusters are deleted by
    /// `ClusterCreationStrategy::destroyClusterHierarchy`, and its surface elements belong to the
    /// state.
    ArrayList<GalerkinElement *> *irregularSubElements; // Sub-elements of a cluster, or NULL
    // Relates the (u, v) parameters of a regular sub-element to those of its
    // parent, NULL for a top-level element
    /// BORROW: entry of the static transform tables of this class, or null; never deleted.
    const Matrix2x2 *transformToParentRef;

    // Not copyable: declared, not defined
    GalerkinElement(const GalerkinElement &);
    GalerkinElement &operator=(const GalerkinElement &);

  public:
    /** Number (row) of the element in the GalerkinElementTable of its state */
    int getNumber() const;

    /** Creates the top-level (surface) element of a face of the face table of the state */
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    /// OWN (return): new object; the caller deletes it.
    static GalerkinElement *createTopLevel(GalerkinState *inGalerkinStateRef, int inFaceIndex);
    /**
    Creates the cluster element of a node of the geometry table of the state;
    its area still needs to be determined
    */
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    /// OWN (return): new object; the caller deletes it.
    static GalerkinElement *createCluster(GalerkinState *inGalerkinStateRef, int inNode);
    ~GalerkinElement();

    static int getNumberOfElements();
    static int getNumberOfClusters();
    static int getNumberOfSurfaceElements();
    /** The top-level element of a face; a missing element is a fatal error */
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    static GalerkinElement *fromFaceIndex(const GalerkinState *galerkinStateRef, int faceIndex);
    static void initializeBasis();

    void regularSubDivide(double epsilon);
    /// BORROW: `uRef`, `vRef`: valid during the call; never deleted here.
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *regularLeafAtPoint(double *uRef, double *vRef);
    /// BORROW: `pRef`: valid during the call; never deleted here.
    int vertices(Vector3Dd *pRef) const;
    /// BORROW: `radiancesRef`: valid during the call; never deleted here.
    int vertexRadiances(ColorRgb *radiancesRef) const;
    /// BORROW: `boundingBoxRef`: can be returned to the caller; never deleted here.
    /// BORROW (return): parameter `boundingBoxRef`; never deleted by the caller.
    AxisAlignedBoundingBox *bounds(AxisAlignedBoundingBox *boundingBoxRef) const;
    Vector3Dd midPoint() const;
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    void initPolygon(ShaftPolygon *polygonRef) const;
    void reAllocCoefficients();

    // Element data kept in the table
    const ColorRgb &getEd() const;
    void setEd(const ColorRgb &value);
    const ColorRgb &getRd() const;
    void setRd(const ColorRgb &value);
    /** Radiance coefficients (basis size of the element), in the table */
    /// BORROW (return): result of `GalerkinElementTable::getRadiance`; never deleted by the caller.
    ColorRgb *getRadiance() const;
    /// BORROW (return): result of `GalerkinElementTable::getReceivedRadiance`; never deleted by the
    /// caller.
    ColorRgb *getReceivedRadiance() const;
    /** Un-shot radiance coefficients, or NULL when the iteration method has none */
    /// BORROW (return): result of `GalerkinElementTable::getUnShotRadiance`; never deleted by the
    /// caller.
    ColorRgb *getUnShotRadiance() const;
    double getArea() const;
    void setArea(double value);
    unsigned char getFlags() const;
    void setFlags(unsigned char value);
    BOOLEAN isCluster() const;
    int getId() const;
    void setId(int value);
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *getParent() const;
    /** Sets the parent pointer and the parent number column */
    /// ARENA: `valueRef`: element of the `GalerkinElementTable` of the state; deleted with its tree
    /// by the solver.
    void setParent(GalerkinElement *valueRef);
    /// BORROW (return): attribute `regularSubElements`; never deleted by the caller.
    GalerkinElement **getRegularSubElements() const;
    /** Sets the children pointers and the first regular child number column */
    /// OWN: `value`: array and its 4 elements; ownership passes to this element; deleted in the
    /// destructor.
    void setRegularSubElements(GalerkinElement **value);
    /// BORROW (return): attribute `irregularSubElements`; never deleted by the caller.
    ArrayList<GalerkinElement *> *getIrregularSubElements() const;
    /// OWN: `value`: list; ownership passes to this element, which must not have another one;
    /// deleted in the destructor.
    void setIrregularSubElements(ArrayList<GalerkinElement *> *value);
    /// BORROW (return): attribute `transformToParentRef`; never deleted by the caller.
    const Matrix2x2 *getTransformToParent() const;
    /// BORROW: `valueRef`: kept in attribute `transformToParentRef` (see its owner); never deleted
    /// here.
    void setTransformToParent(const Matrix2x2 *valueRef);
    /**
    The transform from the (u, v) parameters of the element to those of its
    top-level element, composed into transform, which is returned; NULL
    (and transform untouched) for a top-level element
    */
    /// BORROW: `transformRef`: can be returned to the caller; never deleted here.
    /// BORROW (return): parameter `transformRef`; never deleted by the caller.
    Matrix2x2 *topTransform(Matrix2x2 *transformRef) const;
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
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    Interaction *getInteraction(int index) const;
    /** Appends the link to the list */
    /// BORROW: `linkRef`: valid during the call; never deleted here.
    void addInteraction(const Interaction *linkRef) const;
    /** Replaces the link at the index */
    /// BORROW: `linkRef`: valid during the call; never deleted here.
    void setInteraction(int index, const Interaction *linkRef) const;
    /** Removes the links from the index on */
    void truncateInteractions(int size) const;

    /// BORROW (return): attribute `galerkinStateRef`; never deleted by the caller.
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
    return tableRef->getEd(number);
}

inline void
GalerkinElement::setEd(const ColorRgb &value) {
    tableRef->setEd(number, value);
}

inline const ColorRgb &
GalerkinElement::getRd() const {
    return tableRef->getRd(number);
}

inline void
GalerkinElement::setRd(const ColorRgb &value) {
    tableRef->setRd(number, value);
}

inline ColorRgb *
GalerkinElement::getRadiance() const {
    return tableRef->getRadiance(number);
}

inline ColorRgb *
GalerkinElement::getReceivedRadiance() const {
    return tableRef->getReceivedRadiance(number);
}

inline ColorRgb *
GalerkinElement::getUnShotRadiance() const {
    return tableRef->getUnShotRadiance(number);
}

inline double
GalerkinElement::getArea() const {
    return tableRef->getArea(number);
}

inline void
GalerkinElement::setArea(double value) {
    tableRef->setArea(number, value);
}

inline unsigned char
GalerkinElement::getFlags() const {
    return tableRef->getFlags(number);
}

inline void
GalerkinElement::setFlags(unsigned char value) {
    tableRef->setFlags(number, value);
}

inline BOOLEAN
GalerkinElement::isCluster() const {
    return (tableRef->getFlags(number) & GalerkinElementFlags::IS_CLUSTER_MASK) != 0;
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
    return parentRef;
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
    return transformToParentRef;
}

inline void
GalerkinElement::setTransformToParent(const Matrix2x2 *valueRef) {
    transformToParentRef = valueRef;
}

inline int
GalerkinElement::getParentNumber() const {
    return tableRef->getParent(number);
}

inline int
GalerkinElement::getFirstRegularChildNumber() const {
    return tableRef->getFirstRegularChild(number);
}

inline double
GalerkinElement::getPotential() const {
    return tableRef->getPotential(number);
}

inline void
GalerkinElement::setPotential(double value) {
    tableRef->setPotential(number, value);
}

inline double
GalerkinElement::getReceivedPotential() const {
    return tableRef->getReceivedPotential(number);
}

inline void
GalerkinElement::setReceivedPotential(double value) {
    tableRef->setReceivedPotential(number, value);
}

inline double
GalerkinElement::getUnShotPotential() const {
    return tableRef->getUnShotPotential(number);
}

inline void
GalerkinElement::setUnShotPotential(double value) {
    tableRef->setUnShotPotential(number, value);
}

inline double
GalerkinElement::getDirectPotential() const {
    return tableRef->getDirectPotential(number);
}

inline void
GalerkinElement::setDirectPotential(double value) {
    tableRef->setDirectPotential(number, value);
}

inline double
GalerkinElement::getMinimumArea() const {
    return tableRef->getMinimumArea(number);
}

inline void
GalerkinElement::setMinimumArea(double value) {
    tableRef->setMinimumArea(number, value);
}

inline double
GalerkinElement::getBlockerSize() const {
    return tableRef->getBlockerSize(number);
}

inline void
GalerkinElement::setBlockerSize(double value) {
    tableRef->setBlockerSize(number, value);
}

inline int
GalerkinElement::getNumberOfPatches() const {
    return tableRef->getNumberOfPatches(number);
}

inline void
GalerkinElement::setNumberOfPatches(int value) {
    tableRef->setNumberOfPatches(number, value);
}

inline GalerkinElementRenderMode
GalerkinElement::getChildNumber() const {
    return ((GalerkinElementRenderMode)(tableRef->getChildNumber(number)));
}

inline void
GalerkinElement::setChildNumber(GalerkinElementRenderMode value) {
    tableRef->setChildNumber(number, value);
}

inline char
GalerkinElement::getBasisSize() const {
    return tableRef->getBasisSize(number);
}

inline void
GalerkinElement::setBasisSize(char value) {
    tableRef->setBasisSize(number, value);
}

inline char
GalerkinElement::getBasisUsed() const {
    return tableRef->getBasisUsed(number);
}

inline void
GalerkinElement::setBasisUsed(char value) {
    tableRef->setBasisUsed(number, value);
}

inline int
GalerkinElement::getNumberOfInteractions() const {
    return linkListsRef->getSize(number);
}

inline void
GalerkinElement::addInteraction(const Interaction *linkRef) const {
    linkListsRef->add(number, linkRef->getRow());
}

inline void
GalerkinElement::setInteraction(int index, const Interaction *linkRef) const {
    linkListsRef->set(number, index, linkRef->getRow());
}

inline void
GalerkinElement::truncateInteractions(int size) const {
    linkListsRef->truncate(number, size);
}

inline GalerkinState *
GalerkinElement::getGalerkinState() const {
    return galerkinStateRef;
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
