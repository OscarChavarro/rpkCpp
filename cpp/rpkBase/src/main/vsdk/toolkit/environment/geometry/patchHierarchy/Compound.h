#ifndef __COMPOUND__
#define __COMPOUND__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"

class Compound final : public RpkGeometry {
  public:
    java::ArrayList<RpkGeometry *> *children;

    explicit Compound(java::ArrayList<RpkGeometry *> *geometryList, double epsilon);
    ~Compound() override;

    RpkRayHit *
    discretizationIntersect(
        Ray *ray,
        double minimumDistance,
        double *maximumDistance,
        int hitFlags,
        RpkRayHit *hitStore,
        const RayExclusionSet &exclusions,
        double epsilon) const override;
};

#endif
