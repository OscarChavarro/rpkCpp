#ifndef __PATCH_SET__
#define __PATCH_SET__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"

class PatchSet: public RpkGeometry{
  private:
    ArrayList<Patch *> *patchList;
    bool memoryPoolManaged;

  public:
    explicit PatchSet(const ArrayList<Patch *> *input, double epsilon);
    ~PatchSet();

    RpkRayHit *
    discretizationIntersect(
        Ray *ray,
        double minimumDistance,
        double *maximumDistance,
        int hitFlags,
        RpkRayHit *hitStore,
        const RayExclusionSet &exclusions,
        double epsilon) const;

    ArrayList<Patch *> *getPatchList() const;
    bool isMemoryPoolManaged() const;
    void setMemoryPoolManaged(bool value);
};

#endif
