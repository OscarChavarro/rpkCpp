#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"

RpkRayHit::RpkRayHit():
    point(),
    patch(),
    geometricNormal(),
    material(),
    shadingFrame(),
    uvParameters(),
    flags()
{
}

/**
Checks whether or not the hit record is properly initialised, that
means that at least 'patch' or 'geometry' plus 'point', 'geometricNormal', 'material'
and 'distance' are initialised. Returns TRUE if the structure is properly
initialised and FALSE if not
*/
bool
RpkRayHit::hitInitialised() const {
    return ((flags & RayHitFlag::PATCH) || (flags & RayHitFlag::GEOMETRY))
        && (flags & RayHitFlag::POINT)
        && (flags & RayHitFlag::GEOMETRIC_NORMAL)
        && (flags & RayHitFlag::MATERIAL)
        && (flags & RayHitFlag::DISTANCE);
}

/**
Initialises a hit record. Either patch or geometry shall be non-null. Returns
TRUE if the structure is properly initialised and FALSE if not.
This routine can be used in order to construct BSDF queries at other positions
than hit positions returned by ray intersection routines
*/
bool
RpkRayHit::init(
    const Patch *inPatch,
    const Vector3Dd *inPoint,
    const Vector3Dd *inGeometryNormal,
    const PhongMaterial *inMaterial)
{
    flags = 0;
    patch = inPatch;
    if ( inPatch != nullptr ) {
        flags |= RayHitFlag::PATCH;
    }
    if ( inPoint != nullptr ) {
        point = *inPoint;
        flags |= RayHitFlag::POINT;
    }
    if ( inGeometryNormal != nullptr ) {
        geometricNormal = *inGeometryNormal;
        flags |= RayHitFlag::GEOMETRIC_NORMAL;
    }
    material = inMaterial;
    flags |= RayHitFlag::MATERIAL;
    flags |= RayHitFlag::DISTANCE;
    Vector3Dd localNormal;
    localNormal = Vector3Dd(0, 0, 0);
    shadingFrame.setXAxis(localNormal);
    shadingFrame.setYAxis(localNormal);
    shadingFrame.setZAxis(localNormal);
    uvParameters.setX(0.0);
    uvParameters.setY(0.0);
    return hitInitialised();
}

/**
Fills in (u,v) parameters of hit point on the hit patch, computing it if not
computed before. Returns FALSE if the (u,v) parameters could not be determined
*/
bool
RpkRayHit::computeUv(Vector2Dd *inUv) {
    if ( flags & RayHitFlag::UV ) {
        *inUv = uvParameters;
        return true;
    }

    if ((flags & RayHitFlag::PATCH) && (flags & RayHitFlag::POINT) ) {
        double u = uvParameters.x();
        double v = uvParameters.y();
        patch->uv(&point, &u, &v);
        uvParameters = Vector2Dd(u, v);
        *inUv = uvParameters;
        flags |= RayHitFlag::UV;
        return true;
    }

    return false;
}

/**
Fills in shading normal (Z axis of shading frame) only, avoiding computation
of shading X and Y axis if possible
*/
bool
RpkRayHit::shadingNormal(Vector3Dd *inNormal, double epsilon) {
    if ( flags & RayHitFlag::SHADING_FRAME || flags & RayHitFlag::NORMAL ) {
        *inNormal = shadingFrame.getZAxis();
        return true;
    }

    Vector3Dd localNormal = shadingFrame.getZAxis();
    if ( !pointShadingFrame(nullptr, nullptr, &localNormal, epsilon) ) {
        return false;
    }

    flags |= RayHitFlag::NORMAL;
    shadingFrame.setZAxis(localNormal);
    *inNormal = shadingFrame.getZAxis();
    return true;
}

/**
What the material functions read about the hit point: the shading normal (no
texture coordinate: textures are not supported). *ok tells whether the normal
could be determined.
*/
SurfaceShadingPoint
RpkRayHit::shadingPoint(bool *ok, double epsilon) const {
    Vector3Dd normal;

    const bool normalKnown = const_cast<RpkRayHit *>(this)->shadingNormal(&normal, epsilon);
    if ( !normalKnown ) {
        normal = Vector3Dd(0.0, 0.0, 1.0);
    }

    if ( ok != nullptr ) {
        *ok = normalKnown;
    }

    return SurfaceShadingPoint(normal, normalKnown, Vector3Dd(0.0, 0.0, 0.0), false);
}

/**
Computes shading frame at hit point. Z is the shading normal. Returns FALSE
if the shading frame could not be determined.
If X and Y are null pointers, only the shading normal is returned in Z
possibly avoiding computations of the X and Y axis
*/
bool
RpkRayHit::pointShadingFrame(Vector3Dd *inX, Vector3Dd *inY, Vector3Dd *inZ, double epsilon) {
    if ( !hitInitialised() ) {
        Logger::reportMessage("RayHit", Logger::WARNING, "pointShadingFrame", "uninitialised hit structure");
        return false;
    }

    if ( !computeUv(&uvParameters) ) {
        return false;
    }

    patch->interpolatedFrameAtUv(uvParameters.x(), uvParameters.y(), inX, inY, inZ, epsilon);
    return true;
}

/**
Fills in shading frame: Z is the shading normal
*/
bool
RpkRayHit::setShadingFrame(CoordinateSystem *frame, double epsilon) {
    if ( flags & RayHitFlag::SHADING_FRAME ) {
        frame->setXAxis(shadingFrame.getXAxis());
        frame->setYAxis(shadingFrame.getYAxis());
        frame->setZAxis(shadingFrame.getZAxis());
        return true;
    }

    Vector3Dd shadingX = shadingFrame.getXAxis();
    Vector3Dd shadingY = shadingFrame.getYAxis();
    Vector3Dd shadingZ = shadingFrame.getZAxis();

    if ( !pointShadingFrame(&shadingX, &shadingY, &shadingZ, epsilon) ) {
        return false;
    }

    shadingFrame.setXAxis(shadingX);
    shadingFrame.setYAxis(shadingY);
    shadingFrame.setZAxis(shadingZ);
    flags |= RayHitFlag::SHADING_FRAME | RayHitFlag::NORMAL;

    frame->setXAxis(shadingFrame.getXAxis());
    frame->setYAxis(shadingFrame.getYAxis());
    frame->setZAxis(shadingFrame.getZAxis());
    return true;
}
