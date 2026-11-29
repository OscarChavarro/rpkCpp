#ifndef __ELEMENT__
#define __ELEMENT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix2x2.h"
#include "vsdk/toolkit/common/color/ColorRgbMutable.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/geometry/elements/ElementFlags.h"
#include "vsdk/toolkit/environment/geometry/elements/ElementTypes.h"

class Element {
  private:
    int id; // Unique ID number for the element
    ColorRgbMutable Ed; // Diffuse emittance radiance
    ColorRgbMutable Rd; // Reflectance
    ColorRgbMutable *radiance; // Total radiance on the element as computed so far
    ColorRgbMutable *receivedRadiance; // Radiance received during iteration
    ColorRgbMutable *unShotRadiance; // For progressive refinement radiosity
    double area; // Area of all surfaces contained in the element
    ElementTypes className;
    unsigned char flags;

    Element *parent; // Parent element in a hierarchy, or NULL pointer if there is no parent
    Element **regularSubElements; // For surface elements with regular quadtree subdivision
        // A NULL pointer if there are no regular sub-elements (child element in hierarchy), or a 4-sized
        // array containing with sub-elements. Note both triangles and quads are subdivided in 4.
    ArrayList<Element *> *irregularSubElements; // Hierarchy of clusters
    const Matrix2x2 *transformToParent; // Relates surface element (u, v) coordinates to patch (u, v) coordinates,
        // if non-null, transforms (u, v) coordinates on a sub-element to the (u, v) coordinates
        // of the same point on the parent surface element. It is NULL if the element is a
        // toplevel element for a patch or a cluster element. If non-null it is a sub-element on a patch

  public:
    /*
    The accessors marked virtual are those of the data that a GalerkinElement
    keeps in the GalerkinElementTable of its solve instead of in these fields
    (step 11.1d of doc/typeScriptSharedMemoryAllocationPlan.md); the fields
    are the storage of the other element types
    */
    Element();
    virtual ~Element();

    int getId() const { return id; }
    void setId(int value) { id = value; }
    virtual const ColorRgbMutable &getEd() const { return Ed; }
    virtual void setEd(const ColorRgbMutable &value) { Ed = value; }
    virtual const ColorRgbMutable &getRd() const { return Rd; }
    virtual void setRd(const ColorRgbMutable &value) { Rd = value; }
    virtual ColorRgbMutable *getRadiance() const { return radiance; }
    virtual void setRadiance(ColorRgbMutable *value) { radiance = value; }
    virtual ColorRgbMutable *getReceivedRadiance() const { return receivedRadiance; }
    virtual void setReceivedRadiance(ColorRgbMutable *value) { receivedRadiance = value; }
    virtual ColorRgbMutable *getUnShotRadiance() const { return unShotRadiance; }
    virtual void setUnShotRadiance(ColorRgbMutable *value) { unShotRadiance = value; }
    virtual double getArea() const { return area; }
    virtual void setArea(double value) { area = value; }
    ElementTypes getClassName() const { return className; }
    void setClassName(ElementTypes value) { className = value; }
    virtual unsigned char getFlags() const { return flags; }
    virtual void setFlags(unsigned char value) { flags = value; }
    Element *getParent() const { return parent; }
    virtual void setParent(Element *value) { parent = value; }
    Element **getRegularSubElements() const { return regularSubElements; }
    virtual void setRegularSubElements(Element **value) { regularSubElements = value; }
    ArrayList<Element *> *getIrregularSubElements() const { return irregularSubElements; }
    void setIrregularSubElements(ArrayList<Element *> *value) { irregularSubElements = value; }
    const Matrix2x2 *getTransformToParent() const { return transformToParent; }
    void setTransformToParent(const Matrix2x2 *value) { transformToParent = value; }


    bool isCluster() const;
    Matrix2x2 *topTransform(Matrix2x2 *transform) const;
    void traverseAllLeafElements(void (*traversalCallbackFunction)(Element *));
    void traverseClusterLeafElements(void (*traversalCallbackFunction)(Element *));
    void traverseQuadTreeLeafs(void (*traversalCallbackFunction)(Element *, const RenderOptions *renderOptions), const RenderOptions *renderOptions);

#ifdef RAYTRACING_ENABLED
    bool isLeaf() const;
    Element *childContainingElement(Element *descendant);
    bool traverseAllChildren(void (*traversalCallbackFunction)(Element *)) const;
#endif
};

inline
Element::~Element() {
}

inline bool
Element::isCluster() const {
    return getFlags() & IS_CLUSTER_MASK;
}

#endif
