#ifndef __GATHERING_STRATEGY__
#define __GATHERING_STRATEGY__

#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/galerkin/GalerkinState.h"

/**
Reference:
[COHE1993] Cohen, M. Wallace, J. "Radiosity and Realistic Image Synthesis",
     Academic Press Professional, 1993.
*/

/**
Numerical integration for Jacobi or Gauss-Seidel Galerkin radiosity.
See [COHE1993] section 5.3.2.
*/
class GatheringStrategy {
  protected:
    static double pushPullPotential(GalerkinElement *element, double down, const DirectPotentialTable *directPotentials);

  public:
    GatheringStrategy();
    virtual ~GatheringStrategy();

    virtual bool doGatheringIteration(const Scene *scene, GalerkinState *galerkinState, RendererConfiguration *renderOptions, double epsilon) = 0;
};

#endif
