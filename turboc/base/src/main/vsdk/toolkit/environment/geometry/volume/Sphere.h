#ifndef __SPHERE__
#define __SPHERE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
class Ray;
class RayHit;
#ifndef __TURBOC__
class PolyhedralBoundedSolid;
#endif

class Sphere : public Solid {
private:
    double radius;
    double radiusSquared;
    BOOLEAN validateSurfaceQuery(const Ray& ray, const RayCrossingQuery& query,
        RayFirstHitStatus::Value& failure) const;
    /// BORROW: `resultRef`: valid during the call; never deleted here.
    void fillSurfaceDetail(const Ray& ray, double t, RayHit* resultRef) const;

#ifndef __TURBOC__
    enum {
        DEFAULT_PARALLELS = 8,
        DEFAULT_MERIDIANS = 16,
        MIN_PARALLELS = 2,
        MIN_MERIDIANS = 3
    };

    static Vector3Dd spherePosition(double theta, double t, double r);
    /// OWN (return): new solid; the caller deletes it.
    PolyhedralBoundedSolid* buildPolyhedralBoundedSolid(int nmeridians, int nparalels);
#endif

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;
    explicit Sphere(double r);
    /// OWN (return): new object; the caller deletes it.
    virtual Geometry* copyGeometry() const { return new Sphere(radius); }
    virtual RayCrossingSupport::Value emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const;

    virtual RaySolidQueryStatus::Value classifyRay(const Ray& ray, const RayCrossingQuery& query,
        RaySolidClassification& result) const;

    /// BORROW: `resultRef`, `boundaryRef`: valid during the call; never deleted here.
    virtual RayFirstHitStatus::Value queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
        RayHit* resultRef, RayBoundary* boundaryRef = NULL) const;

    // Returns zero, one or two roots in increasing order without allocation.
    static int intersectionRoots(const Vector3Dd& origin, const Vector3Dd& direction,
        double radius, const RayCrossingQuery& query, double& nearT, double& farT);

    virtual ~Sphere() {}

    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inoutRay) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    // Explicit inclusive interval; the legacy overload queries [0,+infinity).
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    BOOLEAN doIntersectionFirstHit(const Ray& inRay, const RayCrossingQuery& query,
        RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const;
    virtual GeometryContainment::Value classifyPoint(const Vector3Dd& p, double distanceTolerance) const;
    virtual GeometryContainment::Value classifyPointCertified(const Vector3Dd& p, double distanceTolerance) const;
    virtual GeometryContainment::Value classifyBoxCertified(const Vector3Dd& center, const Vector3Dd& halfWidths) const;
    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance);
    virtual void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;

    double getRadius() const;
    // Borrowed reference to this object's intrinsic radius; valid while it lives.
    const double& getRadiusReference() const { return radius; }
    // Signed squared implicit function: negative inside, positive outside.
    double implicitValue(const Vector3Dd& point) const { return point.dotProduct(point) - radiusSquared; }
    // Fast normal for a known nonzero surface point in local coordinates.
    Vector3Dd surfaceNormalAtNonzeroPoint(const Vector3Dd& point) const { return point.normalizedFast(); }
    double getRadiusSquared() const;
    void setRadius(double value);

#ifndef __TURBOC__
    /// OWN (return): new solid or null; the caller deletes it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid();

    /**
    Boundary representation of the sphere, centered at the origin with its
    poles on the Z axis: `parallels` bands of equal latitude step between the
    poles, each one cut into `meridians` sectors starting at +X. The faces
    touching the poles are triangles (a fan around each pole); the faces of
    the other bands are the planar quadrilaterals between two parallels and
    two meridians (two points of each parallel, at the same longitudes).
    @param meridians number of sectors around the Z axis (at least 3)
    @param parallels number of bands from pole to pole (at least 2)
    @return a new boundary representation, owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(int meridians, int parallels);
#endif

    Vector3Dd spherePosition(double theta, double phi);
    Vector3Dd sphereNormal(double theta, double phi);
    Vector3Dd sphereTangent(double theta, double phi);
    Vector3Dd sphereBinormal(double theta, double phi);
};

#endif
