#ifndef __LINKING_CLUSTERED_STRATEGY__
#define __LINKING_CLUSTERED_STRATEGY__

#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinRole.h"

class LinkingClusteredStrategy {
  private:
    static MemoryPool<double> linkingClusteredPool;
    static bool linkingClusteredPoolInitialized;

    static void ensureLinkingClusteredPool();

  public:
    static void
    createInitialLinks(
        GalerkinElement *element,
        GalerkinRole role,
        GalerkinState *galerkinState);
};

#endif
