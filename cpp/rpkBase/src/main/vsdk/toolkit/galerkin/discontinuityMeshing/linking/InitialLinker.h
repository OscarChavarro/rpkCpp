#ifndef __INITIAL_LINKER__
#define __INITIAL_LINKER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

/**
The initial links of the global pass: between every root element of a
receiver patch and every root element of the patches that face it, in patch
order, stored with the receiver. Links with a zero form factor are not
kept. Stateless.
*/
class InitialLinker {
  public:
    /** Links the roots of the receiver mesh with the roots of every mesh facing it */
    static void linkReceiver(
        PatchMesh *receiver,
        const java::ArrayList<PatchMesh *> *meshes,
        const CubatureRule &receiverRule,
        const CubatureRule &sourceRule,
        const VisibilityClassifier &classifier,
        const SceneQuery *sceneQuery,
        WorkerScratch *scratch,
        double epsilon);
};

#endif
