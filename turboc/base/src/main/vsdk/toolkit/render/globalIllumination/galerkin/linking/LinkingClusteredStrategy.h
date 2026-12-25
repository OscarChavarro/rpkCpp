#ifndef __LINKING_CLUSTERED_STRATEGY__
#define __LINKING_CLUSTERED_STRATEGY__

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRole.h"

class LinkingClusteredStrategy {
  public:
    /// BORROW: `elementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    createInitialLinks(
        GalerkinElement *elementRef,
        GalerkinRole role,
        GalerkinState *galerkinStateRef);
};

#endif
