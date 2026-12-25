#ifndef __GATHERING_STRATEGY__
#define __GATHERING_STRATEGY__

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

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
    /// BORROW: `elementRef`, `directPotentialsRef`: valid during the call; never deleted here.
    static double pushPullPotential(GalerkinElement *elementRef, double down, const GalerkinDirectPotentials *directPotentialsRef);

  public:
    GatheringStrategy();
    virtual ~GatheringStrategy();

    /**
    One iteration over the faces. directPotentialsUpdated tells that the host
    rewrote the direct potentials of the faces (importance-driven solves) since
    the previous iteration. Sets galerkinState->isRadianceChanged() when the
    radiance of the faces changed. Returns true when converged
    */
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    virtual BOOLEAN doGatheringIteration(GalerkinState *galerkinStateRef, BOOLEAN directPotentialsUpdated, double epsilon) = 0;
};

#endif
