#ifndef RPK_FACE_RAY_QUERIES_GLSL
#define RPK_FACE_RAY_QUERIES_GLSL

#include "renderPark/planarFaces.glsl"

// The ray queries of faceHierarchy.glsl with the ray tracing hardware
// (--vulkan-method rtx, the HARDWARE_RAYS variant of a stage, which enables
// GL_EXT_ray_query). The acceleration structure (RpkVulkanFaceAccelerationStructure)
// has one box for each face, a little larger than the padded box of
// SceneQuery, whose primitive index is the face in the table. The hardware
// walks a single precision copy of the ray and proposes the boxes along it;
// the faces are tested with faceHit, in the precision of the shader, as in
// the compute variant. Only the order of the tests changes: on a tie at the
// same distance the face later in the table wins, where the hierarchy of the
// compute variant takes the one it visits last.

// RpkVulkanDevice::ACCELERATION_STRUCTURE_BINDING
#define RPK_ACCELERATION_STRUCTURE_BINDING 15

layout(set = 0, binding = RPK_ACCELERATION_STRUCTURE_BINDING) uniform accelerationStructureEXT faceStructure;

// The largest finite single precision number
const float RAY_QUERY_FAR = 3.4028235e38;

// Whether a face is one of the excluded ones (RayExclusionSet: -1 for none)
bool faceExcluded(int face, ivec3 excluded)
{
    return face == excluded.x || face == excluded.y || face == excluded.z;
}

// A single precision distance not below t >= 0, for the interval of the
// hardware
float rayQueryUpperDistance(real t)
{
    if ( !(t < real(RAY_QUERY_FAR)) ) {
        return RAY_QUERY_FAR;
    }
    float value = float(t);
    if ( real(value) < t ) {
        value = uintBitsToFloat(floatBitsToUint(value) + 1u);
    }
    return value;
}

// A single precision distance not above t >= 0
float rayQueryLowerDistance(real t)
{
    float value = float(min(t, real(RAY_QUERY_FAR)));
    if ( real(value) > t && value > 0.0 ) {
        value = uintBitsToFloat(floatBitsToUint(value) - 1u);
    }
    return value;
}

// faceHierarchyAnyHitExcluding of faceHierarchy.glsl
bool faceHierarchyAnyHitExcluding(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    ivec3 excluded)
{
    if ( !(tMax >= tMin) ) {
        return false;
    }
    rayQueryEXT query;
    rayQueryInitializeEXT(query, faceStructure, gl_RayFlagsNoneEXT, 0xFF, vec3(o), rayQueryLowerDistance(tMin),
        vec3(d), rayQueryUpperDistance(tMax));
    FaceHit hit;
    bool found = false;
    while ( rayQueryProceedEXT(query) ) {
        int face = rayQueryGetIntersectionPrimitiveIndexEXT(query, false);
        if ( !faceExcluded(face, excluded) && faceHit(face, o, d, acceptFront, acceptBack, tMin, tMax, hit) ) {
            found = true;
            rayQueryTerminateEXT(query);
        }
    }
    return found;
}

bool faceHierarchyAnyHit(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax)
{
    return faceHierarchyAnyHitExcluding(o, d, acceptFront, acceptBack, tMin, tMax, ivec3(-1));
}

// faceHierarchyClosestHitExcluding of faceHierarchy.glsl. Each better hit
// shortens the interval of the hardware to a distance not below it.
bool faceHierarchyClosestHitExcluding(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    ivec3 excluded, out FaceHit hit)
{
    hit.face = -1;
    if ( !(tMax >= tMin) ) {
        return false;
    }
    real bestT = tMax;
    rayQueryEXT query;
    rayQueryInitializeEXT(query, faceStructure, gl_RayFlagsNoneEXT, 0xFF, vec3(o), rayQueryLowerDistance(tMin),
        vec3(d), rayQueryUpperDistance(tMax));
    FaceHit candidate;
    while ( rayQueryProceedEXT(query) ) {
        int face = rayQueryGetIntersectionPrimitiveIndexEXT(query, false);
        if ( faceExcluded(face, excluded) || !faceHit(face, o, d, acceptFront, acceptBack, tMin, bestT, candidate) ) {
            continue;
        }
        if ( hit.face >= 0 && candidate.t == bestT && candidate.face < hit.face ) {
            continue;
        }
        hit = candidate;
        bestT = candidate.t;
        rayQueryGenerateIntersectionEXT(query, rayQueryUpperDistance(bestT));
    }
    return hit.face >= 0;
}

bool faceHierarchyClosestHit(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    out FaceHit hit)
{
    return faceHierarchyClosestHitExcluding(o, d, acceptFront, acceptBack, tMin, tMax, ivec3(-1), hit);
}

#endif
