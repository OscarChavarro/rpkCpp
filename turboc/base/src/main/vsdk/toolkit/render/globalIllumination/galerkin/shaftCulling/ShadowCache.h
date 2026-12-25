#ifndef __SHADOW_CACHE__
#define __SHADOW_CACHE__

#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.h"

/**
The last faces (face indices of the GalerkinFaceTable) that blocked a shadow
ray of a form factor computation, tested first by the next shadow rays.
Mutable, owned by one form factor computation.
*/
class ShadowCache {
  private:
    static const int MAX_CACHE = 5;
    int faceCache[MAX_CACHE];
    int numberOfCachedFaces;

  public:
    ShadowCache();
    virtual ~ShadowCache();
    /**
    The first cached face that the ray hits from the front within
    [epsilon * *distance, *distance], or -1; on a hit *distance becomes its
    distance
    */
    /// BORROW: `rayRef`, `distanceRef`: valid during the call; never deleted here.
    int cacheHit(const GalerkinFaceTable &faces, const Ray *rayRef, double *distanceRef, const GalerkinRayExclusions &exclusions, double epsilon) const;
    void addToShadowCache(int face);
};

#endif
