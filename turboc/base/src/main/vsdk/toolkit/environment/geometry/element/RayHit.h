#ifndef __RAY_HIT__
#define __RAY_HIT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/SurfaceDetail.h"

/**
RayHit describes the result of a ray/geometry intersection. It is a geometric
record: of the material it only knows an opaque index, that each integrator
resolves in its own table.
*/
class RayHit {
public:
    enum {
        DETAIL_NONE = SurfaceDetail::NONE,
        DETAIL_POINT = SurfaceDetail::POINT,
        DETAIL_NORMAL = SurfaceDetail::NORMAL,
        DETAIL_UV = SurfaceDetail::UV,
        DETAIL_TANGENT = SurfaceDetail::TANGENT,
        DETAIL_ALL = SurfaceDetail::ALL
    };

private:
    Vector3Dd point; // Intersection point coordinates
    Vector3Dd normal; // Surface normal at intersection point
    Vector3Dd tangent; // Surface tangent at intersection point
    // Note that surface binormal at intersection point must be calculated
    // by the application as the cross product (n x t).

    double u; // Texture coordinate of intersection point
    double v;

    // The intersection point in the coordinates of the geometry of the hit
    // body, before its placement, where solid textures are evaluated. Bodies
    // fill it together with `point`.
    Vector3Dd objectPoint;

private:
    Ray ray;
    BOOLEAN hasRay;

    int requiredDetailMask;
    int availableDetailMask;
    BOOLEAN detailAvailabilityKnown;
    BOOLEAN storeRay;
    double hitDistance;
    BOOLEAN hitDistanceKnown;
    // Identity of the hit primitive, -1 when unknown or not applicable: the
    // mesh of a TriangleMeshGroup and the triangle of that mesh (or of a
    // TriangleMesh). It belongs to the query, not to the geometry, so
    // threads sharing one geometry do not overwrite each other's result.
    int meshIndex;
    int triangleIndex;
    // Index of the hit primitive in the prepared scene, -1 when unknown
    int instanceIndex;
    // Opaque material of the hit, -1 when unknown. Each level gives it in its
    // own numbering: a mesh, the index in its materials; a body, the index of
    // `SimpleBody::getAppearance`; a prepared scene, the one of its table.
    int materialIndex;

public:
    RayHit();
    explicit RayHit(int requiredDetailMask);
    RayHit(int requiredDetailMask, BOOLEAN storeRay);
    RayHit(const RayHit& other);
    ~RayHit();

    void clear();
    void reset(int newRequiredDetailMask);
    void resetForDistanceOnly();

    void clone(const RayHit& other);

    // Legacy producers may leave availability unknown; requested is not available.
    BOOLEAN isDetailAvailabilityKnown() const;
    int getAvailableDetailMask() const;
    void beginDetailEvaluation();
    void markDetailAvailable(int mask);

    int getRequiredDetailMask() const;
    void setRequiredDetailMask(int value);

    BOOLEAN shouldStoreRay() const;
    void setStoreRay(BOOLEAN value);

    BOOLEAN needsPoint() const;
    BOOLEAN needsNormal() const;
    BOOLEAN needsTextureCoordinates() const;
    BOOLEAN needsTangent() const;
    BOOLEAN needsAnySurfaceData() const;

    /// BORROW (return): address of `ray`; never deleted by the caller.
    const Ray* getRay() const;
    void setRay(const Ray& value);

    BOOLEAN hasHitDistance() const;
    double getHitDistance() const;
    void setHitDistance(double value);

    int getMeshIndex() const;
    void setMeshIndex(int value);
    int getTriangleIndex() const;
    void setTriangleIndex(int value);
    int getInstanceIndex() const;
    void setInstanceIndex(int value);
    int getMaterialIndex() const;
    void setMaterialIndex(int value);

    /**
    @return true if the ray arrives on the side the normal points to; it needs
    the ray and the normal
    */
    BOOLEAN isFrontFacing() const;

    const Vector3Dd &getPoint() const { return point; }
    void setPoint(const Vector3Dd &value) { point = value; }
    const Vector3Dd &getNormal() const { return normal; }
    void setNormal(const Vector3Dd &value) { normal = value; }
    const Vector3Dd &getTangent() const { return tangent; }
    void setTangent(const Vector3Dd &value) { tangent = value; }
    double getU() const { return u; }
    void setU(double value) { u = value; }
    double getV() const { return v; }
    void setV(double value) { v = value; }
    const Vector3Dd &getObjectPoint() const { return objectPoint; }
    void setObjectPoint(const Vector3Dd &value) { objectPoint = value; }
};

/*
The queries call these for every body or triangle a ray meets. They are inline
because, as calls into the shared library, a mispredicted jump could start
their writes on an object that all the threads read, which takes its cache
line away from the other threads.
*/
inline void RayHit::resetForDistanceOnly()
{
    requiredDetailMask = DETAIL_NONE;
    hasRay = FALSE;
    availableDetailMask = DETAIL_NONE;
    detailAvailabilityKnown = FALSE;
    hitDistance = 0;
    hitDistanceKnown = FALSE;
    meshIndex = -1;
    triangleIndex = -1;
    instanceIndex = -1;
    materialIndex = -1;
}

inline int RayHit::getRequiredDetailMask() const
{
    return requiredDetailMask;
}

inline void RayHit::setRequiredDetailMask(int value)
{
    requiredDetailMask = value;
}

inline BOOLEAN RayHit::shouldStoreRay() const
{
    return storeRay;
}

inline void RayHit::setStoreRay(BOOLEAN value)
{
    storeRay = value;
}

inline BOOLEAN RayHit::needsPoint() const
{
    return (requiredDetailMask & DETAIL_POINT) != 0;
}

inline BOOLEAN RayHit::needsNormal() const
{
    return (requiredDetailMask & DETAIL_NORMAL) != 0;
}

inline BOOLEAN RayHit::needsTextureCoordinates() const
{
    return (requiredDetailMask & DETAIL_UV) != 0;
}

inline BOOLEAN RayHit::needsTangent() const
{
    return (requiredDetailMask & DETAIL_TANGENT) != 0;
}

inline BOOLEAN RayHit::needsAnySurfaceData() const
{
    return requiredDetailMask != DETAIL_NONE;
}

inline const Ray* RayHit::getRay() const
{
    return hasRay ? &ray : (const Ray*)NULL;
}

inline void RayHit::setRay(const Ray& value)
{
    ray = value;
    hasRay = TRUE;
    hitDistance = value.getT();
    hitDistanceKnown = TRUE;
}

inline BOOLEAN RayHit::hasHitDistance() const
{
    return hitDistanceKnown;
}

inline double RayHit::getHitDistance() const
{
    if ( hitDistanceKnown ) {
        return hitDistance;
    }
    if ( hasRay ) {
        return ray.getT();
    }
    return 0;
}

inline void RayHit::setHitDistance(double value)
{
    hitDistance = value;
    hitDistanceKnown = TRUE;
}

inline BOOLEAN RayHit::isDetailAvailabilityKnown() const
{
    return detailAvailabilityKnown;
}

inline int RayHit::getAvailableDetailMask() const
{
    return availableDetailMask;
}

inline void RayHit::beginDetailEvaluation()
{
    availableDetailMask = DETAIL_NONE;
    detailAvailabilityKnown = TRUE;
}

inline void RayHit::markDetailAvailable(int mask)
{
    availableDetailMask |= mask & DETAIL_ALL;
}

inline int RayHit::getMeshIndex() const
{
    return meshIndex;
}

inline void RayHit::setMeshIndex(int value)
{
    meshIndex = value;
}

inline int RayHit::getTriangleIndex() const
{
    return triangleIndex;
}

inline void RayHit::setTriangleIndex(int value)
{
    triangleIndex = value;
}

inline int RayHit::getInstanceIndex() const
{
    return instanceIndex;
}

inline void RayHit::setInstanceIndex(int value)
{
    instanceIndex = value;
}

inline int RayHit::getMaterialIndex() const
{
    return materialIndex;
}

inline void RayHit::setMaterialIndex(int value)
{
    materialIndex = value;
}

#endif
