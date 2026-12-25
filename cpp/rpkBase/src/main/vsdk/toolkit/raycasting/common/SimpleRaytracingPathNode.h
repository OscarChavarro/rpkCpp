/**
Class definition of path nodes. These node are building blocks of paths.
and contain necessary information for raytracing-like algorithms: the vertex
of VITRAL (directions, densities, scattering value) with the RenderPark hit,
the media around it and the links of the path
*/

#ifndef __SIMPLE_RAYTRACING_PATH_NODE__
#define __SIMPLE_RAYTRACING_PATH_NODE__

#include "java/io/PrintStream.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/raycasting/common/BsdfComp.h"
#include "vsdk/toolkit/render/sampling/PathVertex.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"

// Type definitions used in CPathNode

// -- TODO clean up, additional functions that are now duplicated
// -- in the samplers, accessor methods, splitting in a
// -- path node and spear rate connections

class SimpleRaytracingPathNode : public PathVertex {
  private:
    SimpleRaytracingPathNode *nextNode;
    SimpleRaytracingPathNode *previousNode;

  protected:
    SimpleRaytracingPathNode *GetMatchingNode() const;

  public:
    RpkRayHit hit;
    BsdfComp bsdfComp;

    const PhongMaterial *useBsdf; // bsdf used for scattering
    const PhongMaterial *inBsdf; // Medium of incoming ray
    const PhongMaterial *outBsdf; //Medium of a possible transmitted ray (other side of normal)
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
    return (getRayType() == PathRayType::STOPS) || (getRayType() == PathRayType::ENVIRONMENT);
}

#endif
