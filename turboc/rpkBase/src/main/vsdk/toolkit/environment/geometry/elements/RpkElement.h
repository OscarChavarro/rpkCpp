#ifndef __RPK_ELEMENT__
#define __RPK_ELEMENT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix2x2.h"
#include "vsdk/toolkit/common/color/ColorRgbMutable.h"
#include "vsdk/toolkit/environment/geometry/elements/ElementFlags.h"
#include "vsdk/toolkit/environment/geometry/elements/ElementTypes.h"

class RpkElement {
  private:
    int id; // Unique ID number for the element
    ColorRgbMutable selfEmittedRadiance; // Diffuse emittance radiance
    ColorRgbMutable diffuseReflectance; // Reflectance
    ColorRgbMutable *radiance; // Total radiance on the element as computed so far
    ColorRgbMutable *receivedRadiance; // Radiance received during iteration
    ColorRgbMutable *unShotRadiance; // For progressive refinement radiosity
    double area; // Area of all surfaces contained in the element
    ElementTypes className;
    unsigned char flags;

    RpkElement *parent; // Parent element in a hierarchy, or NULL pointer if there is no parent
    RpkElement **regularSubElements; // For surface elements with regular quadtree subdivision
        // A NULL pointer if there are no regular sub-elements (child element in hierarchy), or a 4-sized
        // array containing with sub-elements. Note both triangles and quads are subdivided in 4.
    ArrayList<RpkElement *> *irregularSubElements; // Hierarchy of clusters
    const Matrix2x2 *transformToParent; // Relates surface element (u, v) coordinates to patch (u, v) coordinates,

  public:
    /*
    The accessors marked virtual are those of the data that a GalerkinElement
    keeps in the GalerkinElementTable of its solve instead of in these fields
    (step 11.1d of doc/typeScriptSharedMemoryAllocationPlan.md); the fields
    are the storage of the other element types
    */
    RpkElement();
    virtual ~RpkElement();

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
    RpkElement *getParent() const;
    virtual void setParent(RpkElement *value);
    RpkElement **getRegularSubElements() const;
    virtual void setRegularSubElements(RpkElement **value);
    ArrayList<RpkElement *> *getIrregularSubElements() const;
    void setIrregularSubElements(ArrayList<RpkElement *> *value);
    const Matrix2x2 *getTransformToParent() const;
    void setTransformToParent(const Matrix2x2 *value);

    bool isCluster() const;
    Matrix2x2 *topTransform(Matrix2x2 *transform) const;
    void traverseAllLeafElements(void (*traversalCallbackFunction)(RpkElement *));
    void traverseClusterLeafElements(void (*traversalCallbackFunction)(RpkElement *));

#ifdef RAYTRACING_ENABLED
    bool isLeaf() const;
    RpkElement *childContainingElement(RpkElement *descendant);
    bool traverseAllChildren(void (*traversalCallbackFunction)(RpkElement *)) const;
#endif
};

inline int
RpkElement::getId() const {
    return id;
}

inline void
RpkElement::setId(int value) {
    id = value;
}

inline const ColorRgbMutable &
RpkElement::getEd() const {
    return selfEmittedRadiance;
}

inline void
RpkElement::setEd(const ColorRgbMutable &value) {
    selfEmittedRadiance = value;
}

inline const ColorRgbMutable &
RpkElement::getRd() const {
    return diffuseReflectance;
}

inline void
RpkElement::setRd(const ColorRgbMutable &value) {
    diffuseReflectance = value;
}

inline ColorRgbMutable *
RpkElement::getRadiance() const {
    return radiance;
}

inline void
RpkElement::setRadiance(ColorRgbMutable *value) {
    radiance = value;
}

inline ColorRgbMutable *
RpkElement::getReceivedRadiance() const {
    return receivedRadiance;
}

inline void
RpkElement::setReceivedRadiance(ColorRgbMutable *value) {
    receivedRadiance = value;
}

inline ColorRgbMutable *
RpkElement::getUnShotRadiance() const {
    return unShotRadiance;
}

inline void
RpkElement::setUnShotRadiance(ColorRgbMutable *value) {
    unShotRadiance = value;
}

inline double
RpkElement::getArea() const {
    return area;
}

inline void
RpkElement::setArea(double value) {
    area = value;
}

inline ElementTypes
RpkElement::getClassName() const {
    return className;
}

inline void
RpkElement::setClassName(ElementTypes value) {
    className = value;
}

inline unsigned char
RpkElement::getFlags() const {
    return flags;
}

inline void
RpkElement::setFlags(unsigned char value) {
    flags = value;
}

inline RpkElement *
RpkElement::getParent() const {
    return parent;
}

inline void
RpkElement::setParent(RpkElement *value) {
    parent = value;
}

inline RpkElement **
RpkElement::getRegularSubElements() const {
    return regularSubElements;
}

inline void
RpkElement::setRegularSubElements(RpkElement **value) {
    regularSubElements = value;
}

inline ArrayList<RpkElement *> *
RpkElement::getIrregularSubElements() const {
    return irregularSubElements;
}

inline void
RpkElement::setIrregularSubElements(ArrayList<RpkElement *> *value) {
    irregularSubElements = value;
}

inline const Matrix2x2 *
RpkElement::getTransformToParent() const {
    return transformToParent;
}

inline void
RpkElement::setTransformToParent(const Matrix2x2 *value) {
    transformToParent = value;
}

inline
RpkElement::~RpkElement() {
}

inline bool
RpkElement::isCluster() const {
    return getFlags() & IS_CLUSTER_MASK;
}

#endif
