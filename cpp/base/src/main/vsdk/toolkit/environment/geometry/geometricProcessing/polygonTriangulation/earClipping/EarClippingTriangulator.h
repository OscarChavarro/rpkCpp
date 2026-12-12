#ifndef __EAR_CLIPPING_TRIANGULATOR__
#define __EAR_CLIPPING_TRIANGULATOR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"

/**
Ear clipping [MEIS1975]. The holes are joined first to the outer contour with
bridges [EBER2002], and then the ears of the resulting contour are cut one by
one. It does not add vertices. The contours of the polygon must not cross,
overlap or touch each other, or themselves: a VSDKFatalException is thrown if
that does not allow to finish, but not all the invalid polygons are detected.

It is simpler than the MonotoneDecompositionTriangulator, but it is slower with
many vertices: up to O(n^3) against O(n log* n).
*/
class EarClippingTriangulator : public PolygonTriangulator {
  public:
    using Triangle = java::ArrayList<int>;

    PolygonTriangulation triangulate(const Polygon2D &input) const override;

    /**
    The interior is divided in faces along the segments, and each face is
    triangulated. Parts of segments that do not separate two faces, and points
    inside of a face, are ignored.
    */
    PolygonTriangulation triangulate(const Polygon2D &input,
                                     const TriangulationConstraints &constraints) const override;

    /**
    @param output receives the triangles, instead of its previous content. Each
    one has three indices, from 0, into the vertices of the input polygon (all
    the contours concatenated)
    @param triangleCount receives the number of triangles
    */
    void triangulate(const Polygon2D &input,
                     java::ArrayList<Triangle> &output,
                     int &triangleCount) const;
};

#endif
