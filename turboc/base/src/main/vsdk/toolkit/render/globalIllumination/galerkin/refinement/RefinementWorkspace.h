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
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it; never
    /// deleted here.
    GalerkinVisibilityWorkspace *visibilityWorkspaceRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it; never
    /// deleted here.
    FormFactorWorkspace *formFactorWorkspaceRef;
    /// BORROW: owned by the state or by the worker that made this workspace; must outlive it; never
    /// deleted here.
    ScratchVisibilityWorkspace *scratchVisibilityWorkspaceRef;

  public:
    /// BORROW: `inVisibilityWorkspaceRef`: kept in attribute `visibilityWorkspaceRef` (see its
    /// owner); never deleted here.
    /// BORROW: `inFormFactorWorkspaceRef`: kept in attribute `formFactorWorkspaceRef` (see its
    /// owner); never deleted here.
    /// BORROW: `inScratchVisibilityWorkspaceRef`: kept in attribute `scratchVisibilityWorkspaceRef`
    /// (see its owner); never deleted here.
    RefinementWorkspace(
        GalerkinVisibilityWorkspace *inVisibilityWorkspaceRef,
        FormFactorWorkspace *inFormFactorWorkspaceRef,
        ScratchVisibilityWorkspace *inScratchVisibilityWorkspaceRef);

    /// BORROW (return): attribute `visibilityWorkspaceRef`; never deleted by the caller.
    GalerkinVisibilityWorkspace *getVisibilityWorkspace() const;
    /// BORROW (return): attribute `formFactorWorkspaceRef`; never deleted by the caller.
    FormFactorWorkspace *getFormFactorWorkspace() const;

    /** nullptr unless the clustering strategy is Z-visibility */
    /// BORROW (return): attribute `scratchVisibilityWorkspaceRef`; never deleted by the caller.
    ScratchVisibilityWorkspace *getScratchVisibilityWorkspace() const;
};

inline
RefinementWorkspace::RefinementWorkspace(
    GalerkinVisibilityWorkspace *inVisibilityWorkspaceRef,
    FormFactorWorkspace *inFormFactorWorkspaceRef,
    ScratchVisibilityWorkspace *inScratchVisibilityWorkspaceRef) : visibilityWorkspaceRef(inVisibilityWorkspaceRef), formFactorWorkspaceRef(inFormFactorWorkspaceRef), scratchVisibilityWorkspaceRef(inScratchVisibilityWorkspaceRef) {
}

inline GalerkinVisibilityWorkspace *
RefinementWorkspace::getVisibilityWorkspace() const {
    return visibilityWorkspaceRef;
}

inline FormFactorWorkspace *
RefinementWorkspace::getFormFactorWorkspace() const {
    return formFactorWorkspaceRef;
}

inline ScratchVisibilityWorkspace *
RefinementWorkspace::getScratchVisibilityWorkspace() const {
    return scratchVisibilityWorkspaceRef;
}

#endif
