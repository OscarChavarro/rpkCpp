#ifndef __SCRATCH_RENDERER__
#define __SCRATCH_RENDERER__

#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/galerkin/clustering/ClusterLeafOperation.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"

class ScratchRenderer final: public ClusterLeafOperation {
  private:
    Vector3Dd eyePoint;
    ScratchVisibilityBuffer &target;

  public:
    ScratchRenderer(Vector3Dd inEyePoint, ScratchVisibilityBuffer &inTarget);
    ~ScratchRenderer() final;
    void apply(GalerkinElement *galerkinElement, const GalerkinState *galerkinState, double epsilon) final;
};

#endif
