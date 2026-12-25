#ifndef __LINKING_SIMPLE_STRATEGY__
#define __LINKING_SIMPLE_STRATEGY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRole.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"

class LinkingSimpleStrategy {
  private:
    /// BORROW: `galerkinStateRef`, `candidateListRef`, `topElementRef`: valid during the call;
    /// never deleted here.
    /// BORROW: `topLevelBoundingBoxRef`: kept in attribute `referenceItem1Ref` (see its owner);
    /// never deleted here.
    static void
    createInitialLink(
        const GalerkinState *galerkinStateRef,
        GalerkinRole role,
        const GalerkinCandidateList **candidateListRef,
        GalerkinElement *topElementRef,
        AxisAlignedBoundingBox *topLevelBoundingBoxRef,
        int face,
        double epsilon);

    /// BORROW: `galerkinStateRef`, `candidateListRef`, `topElementRef`: valid during the call;
    /// never deleted here.
    /// BORROW: `topLevelBoundingBoxRef`: kept in attribute `referenceItem1Ref` (see its owner);
    /// never deleted here.
    static void
    geometryLink(
        const GalerkinState *galerkinStateRef,
        GalerkinRole role,
        const GalerkinCandidateList **candidateListRef,
        GalerkinElement *topElementRef,
        AxisAlignedBoundingBox *topLevelBoundingBoxRef,
        int node,
        double epsilon);

  public:
    /// BORROW: `galerkinStateRef`, `topElementRef`: valid during the call; never deleted here.
    static void
    createInitialLinks(
        const GalerkinState *galerkinStateRef,
        GalerkinRole role,
        GalerkinElement *topElementRef,
        double epsilon);
};

#endif
