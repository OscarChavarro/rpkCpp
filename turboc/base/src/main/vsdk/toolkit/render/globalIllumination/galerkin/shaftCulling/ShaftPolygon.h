#ifndef __SHAFT_POLYGON__
#define __SHAFT_POLYGON__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

/**
A convex polygon of at most MAXIMUM_VERTICES vertices (a triangle or a
quadrilateral) in its plane, with the bounds of its vertices: one end of a
polygon-to-polygon shaft (Shaft::constructFromPolygonToPolygon).

Value: built empty, then set once by its maker (GalerkinElement::initPolygon).
*/
class ShaftPolygon {
  private:
    static const int MAXIMUM_VERTICES = 4;

    Vector3Dd normal;
    double planeConstant;
    AxisAlignedBoundingBox bounds;
    Vector3Dd vertex[MAXIMUM_VERTICES];
    int numberOfVertices;

  public:
    /** A polygon without vertices, with empty bounds */
    ShaftPolygon();

    static int getMaximumVertices();

    const Vector3Dd &getNormal() const;
    double getPlaneConstant() const;
    const AxisAlignedBoundingBox &getBounds() const;
    int getNumberOfVertices() const;
    const Vector3Dd &getVertex(int index) const;

    /** The plane of the polygon: normal . x + planeConstant = 0 */
    void setPlane(const Vector3Dd &inNormal, double inPlaneConstant);
    /**
    The vertices of the polygon, in order (at most MAXIMUM_VERTICES); the
    bounds become the empty box expanded by each of them, in that order
    */
    /// BORROW: `inVerticesRef`: valid during the call; never deleted here.
    void setVertices(const Vector3Dd *inVerticesRef, int inNumberOfVertices);
};

#endif
