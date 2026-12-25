#ifndef __TRIANGLE_SPLITTER__
#define __TRIANGLE_SPLITTER__

#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"

/**
Splitting of a leaf triangle element into children
(doc/discontinuityMeshing.md, "Splitting", [LISC1993] figure 2 with
triangles). An element that holds discontinuity segments is cut along the
line of one of them: contact lines first, then by ascending source level,
then the one that splits the area most evenly, ties by segment index. The
line leaves a triangle and a quadrilateral, split along its shorter
diagonal (3 children), or two triangles when it passes through a vertex.
An element without segments, or whose cut would leave a child below the
minimum area or degenerate, is bisected from the midpoint of its longest
edge (2 children). The segments of the parent are clipped to the children.
The split depends only on the element, so it is idempotent and
deterministic. The children start with the radiance of the parent.
Stateless.
*/
class TriangleSplitter {
  private:
    static const int MAXIMUM_CHILDREN = 3;
    // A child below this fraction of its longest edge squared is degenerate
    static const double MINIMUM_SHAPE;

    static double signedDistance(const Vector2Dd &point, const Vector2Dd &origin, const Vector2Dd &direction);
    static double triangleArea(const Vector2Dd &a, const Vector2Dd &b, const Vector2Dd &c);
    static BOOLEAN acceptable(const Vector2Dd &a, const Vector2Dd &b, const Vector2Dd &c, double minimumArea);
    /// BORROW: `elementRef`, `childrenRef`: valid during the call; never deleted here.
    static int cutAlongLine(
        const TriangleElement *elementRef,
        const Vector2Dd &origin,
        const Vector2Dd &direction,
        double minimumArea,
        double tolerance,
        Vector2Dd childrenRef[][3]);
    /// BORROW: `elementRef`: valid during the call; never deleted here.
    static double balanceOf(const TriangleElement *elementRef, const DiscontinuitySegment &segment, double tolerance);
    /// BORROW: `elementRef`, `childrenRef`: valid during the call; never deleted here.
    static int bisect(const TriangleElement *elementRef, Vector2Dd childrenRef[][3]);

  public:
    /**
    Splits a leaf element; does nothing to an element that has children.
    @param nextElementIdRef id of the next element; advanced by the children
    @param minimumArea no cut along a segment leaves a child smaller than this
    @param tolerance length tolerance in the frame of the patch
    */
    /// ARENA: `elementRef`: element of the tree of its `PatchMesh`; deleted with the patch mesh.
    /// BORROW: `nextElementIdRef`: valid during the call; never deleted here.
    static void split(TriangleElement *elementRef, int *nextElementIdRef, double minimumArea, double tolerance);
};

#endif
