#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/PatchSet.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"

PatchSet::PatchSet(const ArrayList<Patch *> *input, double epsilon): RpkGeometry(PATCH_SET) {
    memoryPoolManaged = false;
    patchList = new ArrayList<Patch *>();
    for ( int i = 0; input != NULL && i < input->size(); i++ ) {
        patchList->add(input->get(i));
    }

    RpkGeometry::patchListBounds(getPatchList(), &boundingBox);
    boundingBox = boundingBox.expandedByRelativeMargin(1e-4, epsilon);
    bounded = true;
}

PatchSet::~PatchSet() {
    if ( patchList != NULL ) {
        delete patchList;
        patchList = NULL;
    }
}

/**
DiscretizationIntersect returns NULL is the ray doesn't hit the discretization
of the object. If the ray hits the object, a hit record is returned containing
information about the intersection point. See geometry.h for more explanation

Tests whether the Ray intersect the patches in the list. See geometry.h
(GeomDiscretizationIntersect()) for more explanation
*/
RpkRayHit *
PatchSet::discretizationIntersect(
    Ray *ray,
    double minimumDistance,
    double *maximumDistance,
    int hitFlags,
    RpkRayHit *hitStore,
    const RayExclusionSet &exclusions,
    double epsilon) const
{
    if ( !discretizationIntersectPreTest(ray, minimumDistance, maximumDistance, exclusions, epsilon) ) {
        return NULL;
    }

    return RpkGeometry::patchListIntersect(patchList, ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions);
}

ArrayList<Patch *> *
PatchSet::getPatchList() const {
    return patchList;
}

bool
PatchSet::isMemoryPoolManaged() const {
    return memoryPoolManaged;
}

void
PatchSet::setMemoryPoolManaged(bool value) {
    memoryPoolManaged = value;
}
