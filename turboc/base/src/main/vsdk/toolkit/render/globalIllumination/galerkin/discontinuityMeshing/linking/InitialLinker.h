#ifndef __INITIAL_LINKER__
#define __INITIAL_LINKER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

/**
The initial links of the global pass: between every root element of a
receiver patch and every root element of the patches that face it, in patch
order, stored with the receiver. Links with a zero form factor are not
kept. Stateless.
*/
class InitialLinker {
  public:
    /** Links the roots of the receiver mesh with the roots of every mesh facing it */
    /// BORROW: `receiverRef`, `meshesRef`, `visibilityQueryRef`, `scratchRef`: valid during the
    /// call; never deleted here.
    static void linkReceiver(
        PatchMesh *receiverRef,
        const ArrayList<PatchMesh *> *meshesRef,
        const CubatureRule &receiverRule,
        const CubatureRule &sourceRule,
        const VisibilityClassifier &classifier,
        const GalerkinVisibilityQuery *visibilityQueryRef,
        WorkerScratch *scratchRef,
        double epsilon);
};

#endif
