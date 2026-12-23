#ifndef __REFINEMENT_WORKSPACE__
#define __REFINEMENT_WORKSPACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class ScratchVisibilityWorkspace;

/**
Mutable scratch of hierarchical refinement: the visibility workspace of the
solver state, the solver's form factor and scratch visibility workspaces.
Nothing is owned.

Serial Turbo C++ port: the cpp port's workspace also carries, for its parallel
Jacobi workers, a record of what is to be committed later in the serial order
(RefinementRecord, RefinementEvent), the lock shared for regular subdivision
and the task scheduler (RefinementTask, RefinementScheduler, RefinementGroup);
they are null for the cpp serial solver and are left out here, together with
the code that uses them.
*/
class RefinementWorkspace {
  private:
    GalerkinVisibilityWorkspace *visibilityWorkspace;
    FormFactorWorkspace *formFactorWorkspace;
    ScratchVisibilityWorkspace *scratchVisibilityWorkspace;

  public:
    RefinementWorkspace(
        GalerkinVisibilityWorkspace *inVisibilityWorkspace,
        FormFactorWorkspace *inFormFactorWorkspace,
        ScratchVisibilityWorkspace *inScratchVisibilityWorkspace);

    GalerkinVisibilityWorkspace *getVisibilityWorkspace() const;
    FormFactorWorkspace *getFormFactorWorkspace() const;

    /** nullptr unless the clustering strategy is Z-visibility */
    ScratchVisibilityWorkspace *getScratchVisibilityWorkspace() const;
};

inline
RefinementWorkspace::RefinementWorkspace(
    GalerkinVisibilityWorkspace *inVisibilityWorkspace,
    FormFactorWorkspace *inFormFactorWorkspace,
    ScratchVisibilityWorkspace *inScratchVisibilityWorkspace) : visibilityWorkspace(inVisibilityWorkspace), formFactorWorkspace(inFormFactorWorkspace), scratchVisibilityWorkspace(inScratchVisibilityWorkspace) {
}

inline GalerkinVisibilityWorkspace *
RefinementWorkspace::getVisibilityWorkspace() const {
    return visibilityWorkspace;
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
