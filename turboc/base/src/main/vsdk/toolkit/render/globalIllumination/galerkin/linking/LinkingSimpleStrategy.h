#ifndef __LINKING_SIMPLE_STRATEGY__
#define __LINKING_SIMPLE_STRATEGY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRole.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"

class LinkingSimpleStrategy {
  private:
    static void
    createInitialLink(
        const GalerkinState *galerkinState,
        GalerkinRole role,
        const GalerkinCandidateList **candidateList,
        GalerkinElement *topElement,
        AxisAlignedBoundingBox *topLevelBoundingBox,
        int face,
        double epsilon);

    static void
    geometryLink(
        const GalerkinState *galerkinState,
        GalerkinRole role,
        const GalerkinCandidateList **candidateList,
        GalerkinElement *topElement,
        AxisAlignedBoundingBox *topLevelBoundingBox,
        int node,
        double epsilon);

  public:
    static void
    createInitialLinks(
        const GalerkinState *galerkinState,
        GalerkinRole role,
        GalerkinElement *topElement,
        double epsilon);
};

#endif
