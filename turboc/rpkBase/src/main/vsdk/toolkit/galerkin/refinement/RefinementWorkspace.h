#ifndef __REFINEMENT_WORKSPACE__
#define __REFINEMENT_WORKSPACE__

#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class ScratchVisibilityWorkspace;

/**
Mutable scratch of hierarchical refinement: the scene's query workspace, the
solver's form factor and scratch visibility workspaces. Nothing is owned.

Serial Turbo C++ port: the cpp port's workspace also carries, for its parallel
Jacobi workers, a record of what is to be committed later in the serial order
(RefinementRecord, RefinementEvent), the lock shared for regular subdivision
and the task scheduler (RefinementTask, RefinementScheduler); they are null
for the cpp serial solver and are left out here, together with the code that
uses them.
*/
class RefinementWorkspace {
  private:
    SceneQueryWorkspace *sceneQueryWorkspace;
    FormFactorWorkspace *formFactorWorkspace;
    ScratchVisibilityWorkspace *scratchVisibilityWorkspace;

  public:
    RefinementWorkspace(
        SceneQueryWorkspace *inSceneQueryWorkspace,
        FormFactorWorkspace *inFormFactorWorkspace,
        ScratchVisibilityWorkspace *inScratchVisibilityWorkspace);

    SceneQueryWorkspace *getSceneQueryWorkspace() const;
    FormFactorWorkspace *getFormFactorWorkspace() const;

    /** NULL unless the clustering strategy is Z-visibility */
    ScratchVisibilityWorkspace *getScratchVisibilityWorkspace() const;
};

inline
RefinementWorkspace::RefinementWorkspace(
        SceneQueryWorkspace *inSceneQueryWorkspace,
        FormFactorWorkspace *inFormFactorWorkspace,
        ScratchVisibilityWorkspace *inScratchVisibilityWorkspace) : sceneQueryWorkspace(inSceneQueryWorkspace), formFactorWorkspace(inFormFactorWorkspace), scratchVisibilityWorkspace(inScratchVisibilityWorkspace) {
}

inline SceneQueryWorkspace *
RefinementWorkspace::getSceneQueryWorkspace() const {
    return sceneQueryWorkspace;
}

inline FormFactorWorkspace *
RefinementWorkspace::getFormFactorWorkspace() const {
    return formFactorWorkspace;
}

inline ScratchVisibilityWorkspace *
RefinementWorkspace::getScratchVisibilityWorkspace() const {
    return scratchVisibilityWorkspace;
}

#endif
