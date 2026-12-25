#ifndef __SCRATCH_RENDERER__
#define __SCRATCH_RENDERER__

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"

class ScratchRenderer: public ClusterLeafOperation {
  private:
    Vector3Dd eyePoint;
    ScratchVisibilityBuffer &target;

  public:
    ScratchRenderer(Vector3Dd inEyePoint, ScratchVisibilityBuffer &inTarget);
    ~ScratchRenderer();
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    void apply(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef, double epsilon);
};

#endif
