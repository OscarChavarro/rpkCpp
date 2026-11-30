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
        // the links of the element lives (rows of the link table of the state): when using a
        // shooting algorithm, the links are kept with the source element. When doing gathering,
        // the links are kept with the receiver element

  public:
    /** Number (row) of the element in the GalerkinElementTable of its state */
    int getNumber() const { return number; }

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
    const ColorRgbMutable &getEd() const { return table->getEd(number); }
    void setEd(const ColorRgbMutable &value) { table->setEd(number, value); }
    const ColorRgbMutable &getRd() const { return table->getRd(number); }
    void setRd(const ColorRgbMutable &value) { table->setRd(number, value); }
    /** Radiance coefficients (basis size of the element), in the table */
    ColorRgbMutable *getRadiance() const { return table->getRadiance(number); }
    ColorRgbMutable *getReceivedRadiance() const { return table->getReceivedRadiance(number); }
    /** Un-shot radiance coefficients, or NULL when the iteration method has none */
    ColorRgbMutable *getUnShotRadiance() const { return table->getUnShotRadiance(number); }
    /** The coefficients live in the table: these setters are an error */
    void setRadiance(ColorRgbMutable *value);
    void setReceivedRadiance(ColorRgbMutable *value);
    void setUnShotRadiance(ColorRgbMutable *value);
    double getArea() const { return table->getArea(number); }
    void setArea(double value) { table->setArea(number, value); }
    unsigned char getFlags() const { return table->getFlags(number); }
    void setFlags(unsigned char value) { table->setFlags(number, value); }
    /** Same as Element::isCluster, without the virtual call */
    bool isCluster() const { return (table->getFlags(number) & IS_CLUSTER_MASK) != 0; }
    /** Sets the parent pointer and the parent number column */
    void setParent(Element *value);
    /** Sets the children pointers and the first regular child number column */
    void setRegularSubElements(Element **value);
    /** Number of the parent, or -1 */
    int getParentNumber() const { return table->getParent(number); }
    /** Number of the first of the four (consecutive) regular children, or -1 */
    int getFirstRegularChildNumber() const { return table->getFirstRegularChild(number); }

    // Galerkin data kept in the table
    double getPotential() const { return table->getPotential(number); }
    void setPotential(double value) { table->setPotential(number, value); }
    double getReceivedPotential() const { return table->getReceivedPotential(number); }
    void setReceivedPotential(double value) { table->setReceivedPotential(number, value); }
    double getUnShotPotential() const { return table->getUnShotPotential(number); }
    void setUnShotPotential(double value) { table->setUnShotPotential(number, value); }
    double getDirectPotential() const { return table->getDirectPotential(number); }
    void setDirectPotential(double value) { table->setDirectPotential(number, value); }
    /** Equal to area for a surface element or the area of the smallest surface element in a cluster */
    double getMinimumArea() const { return table->getMinimumArea(number); }
    void setMinimumArea(double value) { table->setMinimumArea(number, value); }
    /** Equivalent blocker size for multi-resolution visibility */
    double getBlockerSize() const { return table->getBlockerSize(number); }
    void setBlockerSize(double value) { table->setBlockerSize(number, value); }
    /** Number of patches in a cluster */
    int getNumberOfPatches() const { return table->getNumberOfPatches(number); }
    void setNumberOfPatches(int value) { table->setNumberOfPatches(number, value); }
    /** Rang nr of regular sub-element in parent */
    GalerkinElementRenderMode getChildNumber() const { return (GalerkinElementRenderMode)(table->getChildNumber(number)); }
    void setChildNumber(GalerkinElementRenderMode value) { table->setChildNumber(number, value); }
    /** Number of coefficients to represent radiance */
    char getBasisSize() const { return table->getBasisSize(number); }
    void setBasisSize(char value) { table->setBasisSize(number, value); }
    /** Number of coefficients effectively used (<=basis_size) */
    char getBasisUsed() const { return table->getBasisUsed(number); }
    void setBasisUsed(char value) { table->setBasisUsed(number, value); }

    // The links of the element: its list in the GalerkinLinkListTable of the
    // state, of rows of the link table of the state. The list is not data of
    // the handle: like the former getInteractions(), it can be changed through
    // a const element
    int getNumberOfInteractions() const {
        return linkLists->getSize(number);
    }
    Interaction *getInteraction(int index) const;
    /** Appends the link to the list */
    void addInteraction(const Interaction *link) const {
        linkLists->add(number, link->getRow());
    }
    /** Replaces the link at the index */
    void setInteraction(int index, const Interaction *link) const {
        linkLists->set(number, index, link->getRow());
    }
    /** Removes the links from the index on */
    void truncateInteractions(int size) const {
        linkLists->truncate(number, size);
    }

    RpkGeometry *getGeometry() const { return geometry; }
    void setGeometry(RpkGeometry *value) { geometry = value; }
    GalerkinState *getGalerkinState() const { return galerkinState; }
    Patch *getPatch() const {
        return patch;
    }

    void setPatch(Patch *inPatch) {
        patch = inPatch;
    }
};

#include "vsdk/toolkit/galerkin/GalerkinState.h"

#endif
