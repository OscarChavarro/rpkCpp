#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
static const Vector3Dd ZERO_VECTOR;

RayHit::RayHit()
    : point(ZERO_VECTOR), normal(ZERO_VECTOR), tangent(ZERO_VECTOR),
      u(0), v(0),
      objectPoint(ZERO_VECTOR),
      ray(),
      hasRay(FALSE),
      requiredDetailMask(DETAIL_ALL),
      storeRay(TRUE),
      hitDistance(0),
      hitDistanceKnown(FALSE),
      meshIndex(-1),
      triangleIndex(-1),
      instanceIndex(-1),
      materialIndex(-1)
{
    clear();
    RaytraceStatistics::recordRayHitInstance();
}

RayHit::RayHit(int requiredDetailMask)
    : point(ZERO_VECTOR), normal(ZERO_VECTOR), tangent(ZERO_VECTOR),
      u(0), v(0),
      objectPoint(ZERO_VECTOR),
      ray(),
      hasRay(FALSE),
      requiredDetailMask(requiredDetailMask),
      storeRay(TRUE),
      hitDistance(0),
      hitDistanceKnown(FALSE),
      meshIndex(-1),
      triangleIndex(-1),
      instanceIndex(-1),
      materialIndex(-1)
{
    clear();
    RaytraceStatistics::recordRayHitInstance();
}

RayHit::RayHit(int requiredDetailMask, BOOLEAN storeRay)
    : point(ZERO_VECTOR), normal(ZERO_VECTOR), tangent(ZERO_VECTOR),
      u(0), v(0),
      objectPoint(ZERO_VECTOR),
      ray(),
      hasRay(FALSE),
      requiredDetailMask(requiredDetailMask),
      storeRay(storeRay),
      hitDistance(0),
      hitDistanceKnown(FALSE),
      meshIndex(-1),
      triangleIndex(-1),
      instanceIndex(-1),
      materialIndex(-1)
{
    clear();
    RaytraceStatistics::recordRayHitInstance();
}

RayHit::RayHit(const RayHit& other)
    : point(ZERO_VECTOR), normal(ZERO_VECTOR), tangent(ZERO_VECTOR),
      u(0), v(0),
      objectPoint(ZERO_VECTOR),
      ray(),
      hasRay(FALSE),
      requiredDetailMask(other.requiredDetailMask),
      storeRay(other.storeRay),
      hitDistance(0),
      hitDistanceKnown(FALSE),
      meshIndex(-1),
      triangleIndex(-1),
      instanceIndex(-1),
      materialIndex(-1)
{
    clone(other);
}

RayHit::~RayHit()
{
}

void RayHit::clear()
{
    point = ZERO_VECTOR;
    normal = ZERO_VECTOR;
    tangent = ZERO_VECTOR;
    u = 0;
    v = 0;
    objectPoint = ZERO_VECTOR;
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

void RayHit::reset(int newRequiredDetailMask)
{
    requiredDetailMask = newRequiredDetailMask;
    clear();
}

void RayHit::clone(const RayHit& other)
{
    RaytraceStatistics::recordHitInfoClone();
    requiredDetailMask = other.requiredDetailMask;
    storeRay = other.storeRay;
    availableDetailMask = other.availableDetailMask;
    detailAvailabilityKnown = other.detailAvailabilityKnown;
    hitDistance = other.hitDistance;
    hitDistanceKnown = other.hitDistanceKnown;
    meshIndex = other.meshIndex;
    triangleIndex = other.triangleIndex;
    instanceIndex = other.instanceIndex;
    materialIndex = other.materialIndex;
    point = other.point;
    normal = other.normal;
    tangent = other.tangent;
    u = other.u;
    v = other.v;
    objectPoint = other.objectPoint;

    hasRay = other.hasRay;
    if ( hasRay ) {
        ray = other.ray;
    }
}

BOOLEAN RayHit::isFrontFacing() const
{
    return hasRay && ray.getDirection().dotProduct(normal) < 0;
}
