#ifndef __QUADRATIC_TRIANGLE__
#define __QUADRATIC_TRIANGLE__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

/**
A triangle of the local mesh of a patch with a quadratic radiance: values at
its 3 vertices and at the midpoints of its 3 edges (the midpoint of the edge
from vertex i to vertex i + 1 is node 3 + i), interpolated with the
quadratic Lagrange basis in barycentric coordinates. Immutable.
*/
class QuadraticTriangle {
  private:
    static constexpr int NUMBER_OF_NODES = 6;

    Vector2Dd vertex[3];
    ColorRgb node[NUMBER_OF_NODES];
    double doubleArea;

  public:
    /**
    @param a, b, c the vertices in the frame of the patch, counter clockwise
    @param values the 6 node values: the vertices, then the edge midpoints
    */
    QuadraticTriangle(const Vector2Dd &a, const Vector2Dd &b, const Vector2Dd &c, const ColorRgb values[6]);

    const Vector2Dd &getVertex(int i) const;

    /** The barycentric coordinates of the point; returns the smallest one (negative outside) */
    double barycentric(const Vector2Dd &point, double lambda[3]) const;

    /** The interpolated radiance at the barycentric coordinates, clamped to zero below */
    ColorRgb valueAt(const double lambda[3]) const;
};

#endif
