/**
Class definition of path nodes. These node are building blocks of paths.
and contain necessary information for raytracing-like algorithms
*/

#ifndef __SIMPLE_RAYTRACING_PATH_NODE__
#define __SIMPLE_RAYTRACING_PATH_NODE__

#include "java/io/PrintStream.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/raycasting/common/BsdfComp.h"
#include "vsdk/toolkit/raycasting/common/PathRayType.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"

// Type definitions used in CPathNode

// -- TODO clean up, additional functions that are now duplicated
// -- in the samplers, accessor methods, splitting in a
// -- path node and spear rate connections

class SimpleRaytracingPathNode {
  private:
    SimpleRaytracingPathNode *nextNode;
    SimpleRaytracingPathNode *previousNode;

  protected:
    SimpleRaytracingPathNode *GetMatchingNode() const;

  public:
    /**
    Heuristic for multiple Importance sampling / weighting
    */
    static double
    multipleImportanceSampling(double a);

    RpkRayHit hit;
    Vector3Dd inDirT; // towards the patch
    Vector3Dd inDirF; // from the patch
    Vector3Dd normal;

    double geometricFactor; // Geometric factor x(i-1) -> x(i)
    double pdfFromPrev;
    double pdfFromNext;
    double rrPdfFromNext; // Path length in other direction not
    //  known beforehand => separate components needed.
    double accumulatedRussianRouletteFactors;

    ColorRgb bsdfEval;
    BsdfComp bsdfComp;

    int usedComponents; // Components used for scattering in this
    // node. For full bsdf sampling, these are all components, independent
    // of which component is actually used (M.I.S.), but other types
    // of sampling are possible.
    int accUsedComponents; // Accumulated used components. This allows
    // one to check immediately if any previous node in the path had a certain
    // scattering component used. accUsed = prev->used | prev->accUsed

    const PhongMaterial *useBsdf; // bsdf used for scattering
    const PhongMaterial *inBsdf; // Medium of incoming ray
    const PhongMaterial *outBsdf; //Medium of a possible transmitted ray (other side of normal)
    PathRayType rayType;
    int depth; // First node in a path has depth 0
    SimpleRaytracingPathNode();
    ~SimpleRaytracingPathNode();

    // Navigation in a path
    SimpleRaytracingPathNode *next() const;
    SimpleRaytracingPathNode *previous() const;
    void setNext(SimpleRaytracingPathNode *node);
    void setPrevious(SimpleRaytracingPathNode *node);
    void attach(SimpleRaytracingPathNode *node);
    void ensureNext();

    const PhongMaterial *getPreviousBsdf() const; // Searches backwards for matching node
    void assignBsdfAndNormal(); // Assigns outgoing bsdf for a filled node

    void print(java::PrintStream *out) const;

    bool ends() const;
};

inline double
SimpleRaytracingPathNode::multipleImportanceSampling(double a) {
    return a * a;
}

inline SimpleRaytracingPathNode *
SimpleRaytracingPathNode::next() const {
    return nextNode;
}

inline SimpleRaytracingPathNode *
SimpleRaytracingPathNode::previous() const {
    return previousNode;
}

inline void
SimpleRaytracingPathNode::setNext(SimpleRaytracingPathNode *node) {
    nextNode = node;
}

inline void
SimpleRaytracingPathNode::setPrevious(SimpleRaytracingPathNode *node) {
    previousNode = node;
}

inline void
SimpleRaytracingPathNode::attach(SimpleRaytracingPathNode *node) {
    nextNode = node;
    node->setPrevious(this);
}

inline void
SimpleRaytracingPathNode::ensureNext() {
    if ( nextNode == nullptr ) {
        attach(new SimpleRaytracingPathNode);
    }
}

inline bool
SimpleRaytracingPathNode::ends() const {
    return (rayType == PathRayType::STOPS) || (rayType == PathRayType::ENVIRONMENT);
}

#endif
