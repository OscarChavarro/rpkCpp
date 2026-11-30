#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/statistics/Statistics.h"
#include "vsdk/toolkit/skin/Compound.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"

/**
Creates a Compound from a list of geometries

Actually, it just counts the number of compounds in the scene and
returns the geometry list
*/
Compound::Compound(java::ArrayList<RpkGeometry *> *geometryList, double epsilon): RpkGeometry(GeometryClassId::COMPOUND) {
    Statistics::instance().reader.numberOfCompounds++;
    children = geometryList;
    RpkGeometry::listBounds(children, &boundingBox);
    boundingBox = boundingBox.expandedByRelativeMargin(1e-4, epsilon);
    bounded = true;
}

Compound::~Compound() {
    Statistics::instance().reader.numberOfCompounds--;
    if ( children != nullptr ) {
        delete children;
        children = nullptr;
    }
}

/**
DiscretizationIntersect returns nullptr is the ray doesn't hit the discretization
of the object. If the ray hits the object, a hit record is returned containing
information about the intersection point. See geometry.h for more explanation
*/
RpkRayHit *
Compound::discretizationIntersect(
    Ray *ray,
    double minimumDistance,
    double *maximumDistance,
    int hitFlags,
    RpkRayHit *hitStore,
    const RayExclusionSet &exclusions,
    double epsilon) const
{
    if ( !discretizationIntersectPreTest(ray, minimumDistance, maximumDistance, exclusions, epsilon) ) {
        return nullptr;
    }

    return RpkGeometry::listDiscretizationIntersect(
            children, ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions, epsilon);
}
