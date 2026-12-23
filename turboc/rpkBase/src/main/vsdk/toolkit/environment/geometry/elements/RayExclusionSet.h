#ifndef __RAY_EXCLUSION_SET__
#define __RAY_EXCLUSION_SET__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/PatchConstants.h"
#include "vsdk/toolkit/environment/geometry/elements/ExcludableGeometry.h"

class Patch;

/**
Patches and geometries that a visibility query must ignore, typically the
source and receiver of a form factor (and their twins), to avoid immediate
self-intersections. The value is built by the caller and passed down every
intersect call, so two queries never see each other's exclusions.

An excluded geometry (a source or receiver cluster) excludes every face
below it, wherever the spatial index stores that face: as part of the
geometry, of a sub-geometry, or as a loose patch. Since faces are numbered
depth-first over the cluster hierarchy (Scene::buildFaceTable()), the faces
below a geometry are a contiguous interval of face indices, so the face test
is two comparisons per excluded geometry and needs no pointers. The caller
gives each geometry together with its face index interval, so this class
only knows geometries by identity (as ExcludableGeometry, the base of
RpkGeometry) and stays below the patch hierarchy level.

Shared, read-only: it has no setters, and every query is const.
*/
class RayExclusionSet {
  private:
    const Patch *excludedPatch[MAX_EXCLUDED_PATCHES];
    const ExcludableGeometry *excludedGeometry1;
    const ExcludableGeometry *excludedGeometry2;
    // Face index intervals of the excluded geometries, empty when first > last
    int excludedFirstFace1;
    int excludedLastFace1;
    int excludedFirstFace2;
    int excludedLastFace2;

  public:
    inline RayExclusionSet();
    inline RayExclusionSet(const Patch *p0, const Patch *p1);
    inline RayExclusionSet(const Patch *p0, const Patch *p1, const Patch *p2);
    inline RayExclusionSet(
        const Patch *p0,
        const Patch *p1,
        const Patch *p2,
        const Patch *p3,
        const ExcludableGeometry *geometry1,
        int firstFace1,
        int lastFace1,
        const ExcludableGeometry *geometry2,
        int firstFace2,
        int lastFace2);

    inline bool excludesPatch(const Patch *patch) const;
    inline bool excludesGeometry(const ExcludableGeometry *geometry) const;
    inline bool excludesFace(int faceIndex) const;
    inline const Patch *getExcludedPatch(int index) const;
    inline const ExcludableGeometry *getExcludedGeometry1() const;
    inline const ExcludableGeometry *getExcludedGeometry2() const;
};

inline
RayExclusionSet::RayExclusionSet():
    excludedPatch(),
    excludedGeometry1(NULL),
    excludedGeometry2(NULL),
    excludedFirstFace1(0),
    excludedLastFace1(-1),
    excludedFirstFace2(0),
    excludedLastFace2(-1)
{
    for ( int i = 0; i < MAX_EXCLUDED_PATCHES; i++ ) {
        excludedPatch[i] = NULL;
    }
}

inline
RayExclusionSet::RayExclusionSet(const Patch *p0, const Patch *p1):
    excludedPatch(),
    excludedGeometry1(NULL),
    excludedGeometry2(NULL),
    excludedFirstFace1(0),
    excludedLastFace1(-1),
    excludedFirstFace2(0),
    excludedLastFace2(-1)
{
    excludedPatch[0] = p0;
    excludedPatch[1] = p1;
    excludedPatch[2] = NULL;
    excludedPatch[3] = NULL;
}

inline
RayExclusionSet::RayExclusionSet(const Patch *p0, const Patch *p1, const Patch *p2):
    excludedPatch(),
    excludedGeometry1(NULL),
    excludedGeometry2(NULL),
    excludedFirstFace1(0),
    excludedLastFace1(-1),
    excludedFirstFace2(0),
    excludedLastFace2(-1)
{
    excludedPatch[0] = p0;
    excludedPatch[1] = p1;
    excludedPatch[2] = p2;
    excludedPatch[3] = NULL;
}

/**
Excludes up to four patches and up to two geometries. firstFace and lastFace
are the face index interval of each geometry (RpkGeometry::getFirstFaceIndex()
and getLastFaceIndex(), valid once Scene::buildFaceTable() has run); a null
geometry must come with an empty interval (first > last)
*/
inline
RayExclusionSet::RayExclusionSet(
    const Patch *p0,
    const Patch *p1,
    const Patch *p2,
    const Patch *p3,
    const ExcludableGeometry *geometry1,
    const int firstFace1,
    const int lastFace1,
    const ExcludableGeometry *geometry2,
    const int firstFace2,
    const int lastFace2):
    excludedPatch(),
    excludedGeometry1(geometry1),
    excludedGeometry2(geometry2),
    excludedFirstFace1(firstFace1),
    excludedLastFace1(lastFace1),
    excludedFirstFace2(firstFace2),
    excludedLastFace2(lastFace2)
{
    excludedPatch[0] = p0;
    excludedPatch[1] = p1;
    excludedPatch[2] = p2;
    excludedPatch[3] = p3;
}

inline bool
RayExclusionSet::excludesPatch(const Patch *patch) const {
    for ( int i = 0; i < MAX_EXCLUDED_PATCHES; i++ ) {
        if ( excludedPatch[i] == patch ) {
            return true;
        }
    }
    return false;
}

inline bool
RayExclusionSet::excludesGeometry(const ExcludableGeometry *geometry) const {
    return geometry == excludedGeometry1 || geometry == excludedGeometry2;
}

/**
True when the face lies below one of the excluded geometries
*/
inline bool
RayExclusionSet::excludesFace(const int faceIndex) const {
    return (faceIndex >= excludedFirstFace1 && faceIndex <= excludedLastFace1)
        || (faceIndex >= excludedFirstFace2 && faceIndex <= excludedLastFace2);
}

inline const Patch *
RayExclusionSet::getExcludedPatch(const int index) const {
    return excludedPatch[index];
}

inline const ExcludableGeometry *
RayExclusionSet::getExcludedGeometry1() const {
    return excludedGeometry1;
}

inline const ExcludableGeometry *
RayExclusionSet::getExcludedGeometry2() const {
    return excludedGeometry2;
}

#endif
