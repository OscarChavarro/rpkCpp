#ifndef __COMPOUND__
#define __COMPOUND__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"

class Compound: public RpkGeometry{
  public:
    ArrayList<RpkGeometry *> *children;

    explicit Compound(ArrayList<RpkGeometry *> *geometryList, double epsilon);
    ~Compound();

    RpkRayHit *
    discretizationIntersect(
        Ray *ray,
        double minimumDistance,
        double *maximumDistance,
        int hitFlags,
        RpkRayHit *hitStore,
        const RayExclusionSet &exclusions,
        double epsilon) const;
};

#endif
