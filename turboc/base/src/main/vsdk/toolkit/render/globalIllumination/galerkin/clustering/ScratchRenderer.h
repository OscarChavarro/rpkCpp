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
    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon);
};

#endif
