#ifndef RPK_FACE_HIERARCHY_GLSL
#define RPK_FACE_HIERARCHY_GLSL

#ifdef HARDWARE_RAYS

// The same queries with the ray tracing hardware
#include "renderPark/faceRayQueries.glsl"

#else

#include "renderPark/planarFaces.glsl"

// Ray queries over the hierarchy of the faces (root 0), as SceneQuery does
// over its PreparedScene. The boxes are the padded face boxes of SceneQuery,
// rounded outward to float by VITRAL's flatten.

// Deeper than BinnedSahHierarchy::MAXIMUM_DEPTH plus one: a visit pushes two
// children and pops one
const int FACE_HIERARCHY_STACK_SIZE = 64;

// Whether a face is one of the excluded ones (RayExclusionSet: -1 for none)
bool faceExcluded(int face, ivec3 excluded)
{
    return face == excluded.x || face == excluded.y || face == excluded.z;
}

// Whether the ray hits any face on an accepted side with tMin <= t <= tMax,
// other than the excluded ones: SceneRayQuery::anyHitInRanges with
// PlanarFaceTable::rangeHit, filtered as SceneFaceRayTest
bool faceHierarchyAnyHitExcluding(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    ivec3 excluded)
{
    rvec3 inverse = inverseDirection(d);
    int stack[FACE_HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    stack[stackSize++] = 0;
    FaceHit hit;
    while ( stackSize > 0 ) {
        int node = stack[--stackSize];
        if ( enterNode(node, o, inverse, tMin, tMax) == REAL_MAX ) {
            continue;
        }
        int first = hierarchyNodes[node].leftOrFirst;
        int count = hierarchyNodes[node].count;
        for ( int i = first; i < first + count; i++ ) {
            if ( !faceExcluded(i, excluded) && faceHit(i, o, d, acceptFront, acceptBack, tMin, tMax, hit) ) {
                return true;
            }
        }
        if ( count == 0 ) {
            stack[stackSize++] = first;
            stack[stackSize++] = first + 1;
        }
    }
    return false;
}

bool faceHierarchyAnyHit(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax)
{
    return faceHierarchyAnyHitExcluding(o, d, acceptFront, acceptBack, tMin, tMax, ivec3(-1));
}

// The nearest hit on an accepted side with tMin <= t <= tMax, other than the
// excluded faces (an excluded face does not shorten the ray):
// SceneRayQuery::closestHitInRanges with PlanarFaceTable::rangeHit, in the
// order of BinnedSahTraversal::traverseNodes (the nearer child first, the
// right one on a tie; a later face at the same distance wins)
bool faceHierarchyClosestHitExcluding(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    ivec3 excluded, out FaceHit hit)
{
    hit.face = -1;
    rvec3 inverse = inverseDirection(d);
    real bestT = tMax;
    real rootDistance = enterNode(0, o, inverse, tMin, bestT);
    if ( rootDistance == REAL_MAX ) {
        return false;
    }
    int stack[FACE_HIERARCHY_STACK_SIZE];
    real distances[FACE_HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    stack[stackSize] = 0;
    distances[stackSize] = rootDistance;
    stackSize++;
    while ( stackSize > 0 ) {
        stackSize--;
        if ( distances[stackSize] > bestT ) {
            continue;
        }
        int node = stack[stackSize];
        int first = hierarchyNodes[node].leftOrFirst;
        int count = hierarchyNodes[node].count;
        if ( count > 0 ) {
            for ( int i = first; i < first + count; i++ ) {
                if ( !faceExcluded(i, excluded) && faceHit(i, o, d, acceptFront, acceptBack, tMin, bestT, hit) ) {
                    bestT = hit.t;
                }
            }
            continue;
        }
        int left = first;
        int right = first + 1;
        real dl = enterNode(left, o, inverse, tMin, bestT);
        real dr = enterNode(right, o, inverse, tMin, bestT);
        if ( dl != REAL_MAX && dr != REAL_MAX && dl < dr ) {
            int swapNode = left;
            left = right;
            right = swapNode;
            real swapDistance = dl;
            dl = dr;
            dr = swapDistance;
        }
        if ( dl != REAL_MAX ) {
            stack[stackSize] = left;
            distances[stackSize] = dl;
            stackSize++;
        }
        if ( dr != REAL_MAX ) {
            stack[stackSize] = right;
            distances[stackSize] = dr;
            stackSize++;
        }
    }
    return hit.face >= 0;
}

bool faceHierarchyClosestHit(rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    out FaceHit hit)
{
    return faceHierarchyClosestHitExcluding(o, d, acceptFront, acceptBack, tMin, tMax, ivec3(-1), hit);
}

#endif

#endif
