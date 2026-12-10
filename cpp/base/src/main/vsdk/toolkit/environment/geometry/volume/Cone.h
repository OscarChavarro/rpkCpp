//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [ROTH1982] Roth Scott D. "Ray Casting for Modeling Solids", Computer    =
//=     Graphics and Image Processing 18(2), 1982.                          =

#ifndef __CONE__
#define __CONE__

#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
class PolyhedralBoundedSolid;
class Ray;
class RayHit;

/**
A cone along +Z with its base on the plane z = 0: a cylinder when both radii
are equal, a cone with its apex at one end when one radius is 0, and a
truncated cone otherwise.

Its three parts, the lateral surface (the side), the bottom disk and the top
disk, are present or not independently, as the parts of the VRML 97
`Cylinder` and `Cone` nodes. They are fixed at construction. A disk of radius
0 does not exist, whatever its flag. The cone is closed (a solid) when it has
its side and every disk of radius greater than 0; otherwise it is an open
surface:
  - rays only hit the parts that are present;
  - the classification of rays and points ([ROTH1982] CSG) is only defined
    for the closed cone, and reports `Unsupported` for an open one;
  - its boundary representation is an open lamina (see
    `exportToPolyhedralBoundedSolid`);
  - its bounds are those of the closed cone.
*/
class Cone : public Solid {
private:
    double bottomRadius; // Radius at the base
    double topRadius;    // Radius at the top
    double height;       // Height
    bool withSide;
    bool withBottom;
    bool withTop;

    /// Parts of the cone, to tag a hit
    static const int PART_NONE = 0;
    static const int PART_SIDE = 1;
    static const int PART_BOTTOM = 2;
    static const int PART_TOP = 3;

    static const int DEFAULT_CIRCUMFERENCE_DIVISIONS = 36;
    static const int DEFAULT_HEIGHT_DIVISIONS = 1;
    static const int MIN_CIRCUMFERENCE_DIVISIONS = 3;
    static const int MIN_HEIGHT_DIVISIONS = 1;

    static double sq(double v);

    /**
    Distance along the ray to the lateral surface, the points with
    x^2 + y^2 = radius(z)^2 and 0 <= z <= height, where the radius changes
    linearly from `bottomRadius` to `topRadius`. It includes the cylinder
    (constant radius), the cone (one radius is 0) and the truncated cone. A
    ray which starts inside the solid gets the point where it goes out.
    @return 1e308 when there is no intersection
    */
    double lateralSurfaceDistance(const Ray& ray, double afterT) const;
    bool isOnLateralSurface(double oz, double dz, double t, double afterT) const;

    /**
    Distance along the ray to the disk of the given radius at height z, only
    if it is greater than `afterT`.
    @return 1e308 when there is no intersection
    */
    static double capDistance(const Ray& ray, double z, double radius,
        double afterT);

    /**
    First hit with a part of the cone that is present, strictly after
    `afterT`.
    @param part set to the part hit
    @return 1e308 when there is no intersection
    */
    double firstSurfaceHit(const Ray& ray, double afterT, int& part) const;

    /**
    Point and normal of the hit at `t` on the given part, marked as
    available in `hit`.
    */
    void fillSurfaceData(const Ray& ray, double t, int part, RayHit* hit) const;

    bool hasValidParameters() const;

    /**
    @return true when the query cannot be answered, with the reason in
    `failure`
    */
    bool validateQuery(const Ray& ray, const RayCrossingQuery& query,
        RayFirstHitStatus& failure) const;

    /**
    Interval of the parameter of the line of the ray inside the closed cone
    (a convex set, so there is at most one).
    @return false when the line misses the cone
    */
    bool interiorInterval(const Ray& ray, double* start, double* end) const;

    /**
    Parameters of the hits of the line of the ray with the parts that are
    present, sorted and without repetitions.
    @return how many there are, at most 4
    */
    int surfaceHits(const Ray& ray, double hits[4]) const;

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

    /**
    Open lamina of the side and one disk (both radii greater than 0): a cup
    whose rim is at the end without disk (see
    `exportToPolyhedralBoundedSolid`).
    */
    PolyhedralBoundedSolid* buildCupLamina(int nsides, bool bottomDisk);

    /**
    Circular laminae of the disks, one shell each, in a new solid (empty
    without disks).
    */
    PolyhedralBoundedSolid* buildDiskLaminae(int nsides, bool bottomDisk,
        bool topDisk);

public:
    /**
    A closed cone, with its side and both disks.
    */
    Cone(double bottomRadius, double topRadius, double height);

    /**
    A cone with only the given parts.
    */
    Cone(double bottomRadius, double topRadius, double height, bool withSide,
        bool withBottom, bool withTop);
    virtual ~Cone() {}

    bool hasSide() const;
    bool hasBottom() const;
    bool hasTop() const;

    /**
    @return true when the cone has its side and every disk of radius greater
    than 0, so it bounds a volume
    */
    bool isClosed() const;

    double getBottomRadius() const;
    double getTopRadius() const;
    double getHeight() const;
    void setBottomRadius(double value);
    void setTopRadius(double value);
    void setHeight(double value);

    // The other overloads of the base (the one with the workspace) stay visible
    using Solid::doIntersectionFirstHit;
    Ray* doIntersectionFirstHit(const Ray& inOutRay) const;
    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const override;
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outData) const override;
    /**
    Check the general interface contract in superclass method
    Geometry.doContainmentTest. An open cone has no interior: a point within
    the tolerance of a part that is present is `LIMIT`, and any other point
    `OUTSIDE`.
    */
    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance) override;

    /**
    The crossings of the closed cone enter and leave its interior; those of
    an open cone are `Tangent`, as it has no interior.
    */
    RayCrossingSupport emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const override;
    RayFirstHitStatus queryFirstHit(const Ray& ray,
        const RayCrossingQuery& query, RayHit* result,
        RayBoundary* boundary = nullptr) const override;
    RayFirstHitStatus querySurfaceDetail(const Ray& ray,
        const RayBoundary& boundary, RayHit* hit) const override;

    /**
    Classifies the ray against the interior of the closed cone, following
    the contract of `Geometry.classifyRay`. An open cone reports
    `Unsupported`.
    */
    RaySolidQueryStatus classifyRay(const Ray& ray,
        const RayCrossingQuery& query,
        RaySolidClassification& result) const override;

    /**
    `Inside`, `Boundary` or `Outside` for the closed cone (see
    `doContainmentTest`); `Unsupported` for an open one.
    */
    GeometryContainment classifyPoint(const Vector3Dd& p,
        double distanceTolerance) const override;
    virtual double* getMinMax() const override;
    // Finite solid bounds: |x|,|y| <= max radius and 0 <= z <= height.
    void getBounds(GeometryBounds& result) const override;

    /**
    @return a new boundary representation of the cone with the default
    divisions, owned by the caller
    */
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() override;

    /**
    Boundary representation of the parts of the cone (a cylinder when both
    radii are equal), with its base on the plane z = 0 and its axis on +Z.
    The rings of vertices start at +X and go counterclockwise seen from +Z.
    `withCaps` false leaves out both disks, whatever the flags of the cone.

    A closed cone (see `isClosed`) gives the closed solid: the lateral
    surface plus the disks of the radii which are not zero.

    An open cone gives a lamina: a valid boundary representation that
    encloses no volume, made of two sheets of coincident faces of opposite
    orientation. Sheets are joined where a part ends without a neighbour:
      - Side and one disk (both radii not zero): a cup. A circular lamina at
        the end without disk is swept twice to the other end, by its face
        that looks there (the outer sheet: outer side and outer disk) and
        then by its other face (the inner sheet), [MANT1988] 12.3.1. It has
        the topology of a sphere.
      - Disks without side: one circular lamina ([MANT1988] 12.2) per disk,
        each one a shell of its own. Face 1 of each one looks at +Z, face 2
        at -Z.
      - No part: an empty solid, without faces.
      - The side alone, below.

    The lamina of the side alone is the lateral
    surface, an open curved surface without caps: a lamina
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
    @param withCaps true for the parts of the cone, false for its side only
    @return a new boundary representation of the cone, owned by the caller
    */
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(
        int circumferenceDivisions, int heightDivisions, bool withCaps = true);

};

#endif
