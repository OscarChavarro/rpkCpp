#ifndef __CONE__
#define __CONE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
class PolyhedralBoundedSolid;
class Ray;
class RayHit;

class Cone : public Solid {
private:
    double bottomRadius; // Radius at the base
    double topRadius;    // Radius at the top
    double height;       // Height

    enum {
        DEFAULT_CIRCUMFERENCE_DIVISIONS = 36,
        DEFAULT_HEIGHT_DIVISIONS = 1,
        MIN_CIRCUMFERENCE_DIVISIONS = 3,
        MIN_HEIGHT_DIVISIONS = 1
    };

    static double sq(double v);

    /**
    Distance along the ray to the lateral surface, the points with
    x^2 + y^2 = radius(z)^2 and 0 <= z <= height, where the radius changes
    linearly from `bottomRadius` to `topRadius`. It includes the cylinder
    (constant radius), the cone (one radius is 0) and the truncated cone. A
    ray which starts inside the solid gets the point where it goes out.
    @return 1e308 when there is no intersection
    */
    double lateralSurfaceDistance(const Ray& ray) const;
    BOOLEAN isOnLateralSurface(double oz, double dz, double t) const;

    /**
    Distance along the ray to the disk of the given radius at height z.
    @return 1e308 when there is no intersection
    */
    static double capDistance(const Ray& ray, double z, double radius);

    /**
    Splits face `faceId`, a single loop polygon, into a fan of triangles
    towards a new vertex at (0, 0, `apexZ`); the face keeps one of the
    triangles.
    */
    static void closeFaceToApex(PolyhedralBoundedSolid* solid, int faceId,
        double apexZ);

    PolyhedralBoundedSolid* buildPolyhedralBoundedSolid(int nsides,
        int heightDivisions);

    /**
    Open lamina of the lateral surface (see `exportToPolyhedralBoundedSolid`
    with `withCaps` false).
    */
    PolyhedralBoundedSolid* buildOpenLamina(int nsides);

public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    Cone(double bottomRadius, double topRadius, double height);
    virtual ~Cone() {}

    double getBottomRadius() const;
    double getTopRadius() const;
    double getHeight() const;
    void setBottomRadius(double value);
    void setTopRadius(double value);
    void setHeight(double value);

    Ray* doIntersectionFirstHit(const Ray& inOutRay) const;
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const;
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outData) const;
    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance);
    virtual double* getMinMax() const;
    // Finite solid bounds: |x|,|y| <= max radius and 0 <= z <= height.
    virtual void getBounds(GeometryBounds& result) const;

    /**
    @return a new boundary representation of the cone with the default
    divisions, owned by the caller
    */
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid();

    /**
    Boundary representation of the cone (a cylinder when both radii are
    equal), with its base on the plane z = 0 and its axis on +Z. The rings
    of vertices start at +X and go counterclockwise seen from +Z.

    With `withCaps` true (default) it is the closed solid: the lateral
    surface plus the disks of the radii which are not zero.

    With `withCaps` false it is a valid boundary representation of the
    lateral surface alone, an open curved surface without caps: a lamina
    ([MANT1988] 12.2, generalized from the planar circular lamina) with two
    coincident sides of opposite orientation, so it encloses no volume.
      - When both radii are not zero (cylinder or frustum) the lamina is
        built from a washer (`Tube::createWasherLamina`) whose inner ring is
        moved to z = height with the top radius, and both of its faces are
        split into the planar quadrilaterals between the two rings (a
        `lmekr` joins both loops of each face and `smef` splits it). The
        lamina has the topology of a torus (genus 1). Faces 1 and
        3 to `circumferenceDivisions` + 1 are the outer side (normals away
        from the axis); faces 2 and `circumferenceDivisions` + 2 to
        2 * `circumferenceDivisions` are the inner side.
      - When one radius is zero (cone with apex) it is a circular lamina
        whose two faces are split into triangle fans, each one towards its
        own apex vertex (both at the same point), so the lamina has the
        topology of a sphere. Face 1 and faces 3 to
        `circumferenceDivisions` + 1 are the outer side; face 2 and the
        rest are the inner side.
        When the zero radius is the bottom one the sides are exchanged.
    The open lamina has a single band of faces along the axis:
    `heightDivisions` is not used.

    @param circumferenceDivisions sides of the cone base (at least 3)
    @param heightDivisions vertical subdivisions of the closed solid (at
    least 1)
    @param withCaps true for the closed solid, false for the open lamina of
    the lateral surface
    @return a new boundary representation of the cone, owned by the caller
    */
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(
        int circumferenceDivisions, int heightDivisions, BOOLEAN withCaps = TRUE);

};

#endif
