#ifndef __FILLED_REGION__
#define __FILLED_REGION__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h"

/**
Connected piece of the interior of a polygon. The outer contour is
counterclockwise and the holes are clockwise.
*/
class _FilledRegion {
  private:
    java::ArrayList<_IndexedVertex> outer;
    java::ArrayList< java::ArrayList<_IndexedVertex> > holes;

  public:
    // Only used by ArrayList
    _FilledRegion() : outer(), holes() {}
    explicit _FilledRegion(const java::ArrayList<_IndexedVertex> &inOuter)
        : outer(inOuter), holes() {}

    const java::ArrayList<_IndexedVertex> &getOuter() const { return outer; }
    const java::ArrayList< java::ArrayList<_IndexedVertex> > &getHoles() const
    {
        return holes;
    }
    void addHole(const java::ArrayList<_IndexedVertex> &hole) { holes.add(hole); }
};

#endif
