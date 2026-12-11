#ifndef __LINKING_SIMPLE_STRATEGY__
#define __LINKING_SIMPLE_STRATEGY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinRole.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinState.h"

class LinkingSimpleStrategy {
  private:
    static void
    createInitialLink(
        const Scene *scene,
        const GalerkinState *galerkinState,
        GalerkinRole role,
        java::ArrayList<RpkGeometry *> **candidateList,
        GalerkinElement *topElement,
        AxisAlignedBoundingBox *topLevelBoundingBox,
        Patch *patch,
        double epsilon);

    static void
    geometryLink(
        const Scene *scene,
        const GalerkinState *galerkinState,
        GalerkinRole role,
        java::ArrayList<RpkGeometry *> **candidateList,
        GalerkinElement *topElement,
        AxisAlignedBoundingBox *topLevelBoundingBox,
        RpkGeometry *geometry,
        double epsilon);

  public:
    static void
    createInitialLinks(
        const Scene *scene,
        const GalerkinState *galerkinState,
        GalerkinRole role,
        GalerkinElement *topElement,
        double epsilon);
};

#endif
