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

  public:
    /*
    The accessors marked virtual are those of the data that a GalerkinElement
    keeps in the GalerkinElementTable of its solve instead of in these fields
    (step 11.1d of doc/typeScriptSharedMemoryAllocationPlan.md); the fields
    are the storage of the other element types
    */
    Element();
    virtual ~Element();

    int getId() const;
    void setId(int value);
    virtual const ColorRgbMutable &getEd() const;
    virtual void setEd(const ColorRgbMutable &value);
    virtual const ColorRgbMutable &getRd() const;
    virtual void setRd(const ColorRgbMutable &value);
    virtual ColorRgbMutable *getRadiance() const;
    virtual void setRadiance(ColorRgbMutable *value);
    virtual ColorRgbMutable *getReceivedRadiance() const;
    virtual void setReceivedRadiance(ColorRgbMutable *value);
    virtual ColorRgbMutable *getUnShotRadiance() const;
    virtual void setUnShotRadiance(ColorRgbMutable *value);
    virtual double getArea() const;
    virtual void setArea(double value);
    ElementTypes getClassName() const;
    void setClassName(ElementTypes value);
    virtual unsigned char getFlags() const;
    virtual void setFlags(unsigned char value);
    Element *getParent() const;
    virtual void setParent(Element *value);
    Element **getRegularSubElements() const;
    virtual void setRegularSubElements(Element **value);
    ArrayList<Element *> *getIrregularSubElements() const;
    void setIrregularSubElements(ArrayList<Element *> *value);
    const Matrix2x2 *getTransformToParent() const;
    void setTransformToParent(const Matrix2x2 *value);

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

inline int
Element::getId() const {
    return id;
}

inline void
Element::setId(int value) {
    id = value;
}

inline const ColorRgbMutable &
Element::getEd() const {
    return Ed;
}

inline void
Element::setEd(const ColorRgbMutable &value) {
    Ed = value;
}

inline const ColorRgbMutable &
Element::getRd() const {
    return Rd;
}

inline void
Element::setRd(const ColorRgbMutable &value) {
    Rd = value;
}

inline ColorRgbMutable *
Element::getRadiance() const {
    return radiance;
}

inline void
Element::setRadiance(ColorRgbMutable *value) {
    radiance = value;
}

inline ColorRgbMutable *
Element::getReceivedRadiance() const {
    return receivedRadiance;
}

inline void
Element::setReceivedRadiance(ColorRgbMutable *value) {
    receivedRadiance = value;
}

inline ColorRgbMutable *
Element::getUnShotRadiance() const {
    return unShotRadiance;
}

inline void
Element::setUnShotRadiance(ColorRgbMutable *value) {
    unShotRadiance = value;
}

inline double
Element::getArea() const {
    return area;
}

inline void
Element::setArea(double value) {
    area = value;
}

inline ElementTypes
Element::getClassName() const {
    return className;
}

inline void
Element::setClassName(ElementTypes value) {
    className = value;
}

inline unsigned char
Element::getFlags() const {
    return flags;
}

inline void
Element::setFlags(unsigned char value) {
    flags = value;
}

inline Element *
Element::getParent() const {
    return parent;
}

inline void
Element::setParent(Element *value) {
    parent = value;
}

inline Element **
Element::getRegularSubElements() const {
    return regularSubElements;
}

inline void
Element::setRegularSubElements(Element **value) {
    regularSubElements = value;
}

inline ArrayList<Element *> *
Element::getIrregularSubElements() const {
    return irregularSubElements;
}

inline void
Element::setIrregularSubElements(ArrayList<Element *> *value) {
    irregularSubElements = value;
}

inline const Matrix2x2 *
Element::getTransformToParent() const {
    return transformToParent;
}

inline void
Element::setTransformToParent(const Matrix2x2 *value) {
    transformToParent = value;
}

inline
Element::~Element() {
}

inline bool
Element::isCluster() const {
    return getFlags() & IS_CLUSTER_MASK;
}

#endif
