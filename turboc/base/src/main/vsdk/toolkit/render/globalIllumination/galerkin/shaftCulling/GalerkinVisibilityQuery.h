#ifndef __GALERKIN_VISIBILITY_QUERY__
#define __GALERKIN_VISIBILITY_QUERY__

#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.h"

/**
The visibility query a Galerkin solve needs from its host: whether a ray is
blocked by some face of the GalerkinFaceTable. Faces are known by their index
in that table, and the exclusions are sets of face indices
(GalerkinRayExclusions), so the solver does not know how the host stores or
indexes its scene. The host implements it with whatever spatial index it has;
the solver tests its own candidate lists (shaft culling) without it.

Shared, read-only: every query is const and writes only to the distance and
the workspace it is given, so one query serves every thread, each one with
its own workspace.
*/
class GalerkinVisibilityQuery {
  private:
    // Not copyable: declared, not defined
    GalerkinVisibilityQuery(const GalerkinVisibilityQuery &);
    GalerkinVisibilityQuery &operator=(const GalerkinVisibilityQuery &);

  protected:
    GalerkinVisibilityQuery();

  public:
    virtual ~GalerkinVisibilityQuery();

    /** A new workspace for one thread; the caller owns it */
    /// OWN (return): new workspace; the caller deletes it.
    virtual GalerkinVisibilityWorkspace *newWorkspace() const = 0;

    /**
    Some face, front facing the ray and not excluded, that the ray hits at a
    distance in [minimumDistance, *maximumDistance]: returns its face index and
    sets *maximumDistance to its distance, or returns -1 and leaves
    *maximumDistance unchanged when there is none. Which blocker is returned
    when several are hit is up to the host; the visibility answer is the same
    */
    /// BORROW: `rayRef`, `maximumDistanceRef`, `workspaceRef`: valid during the call; never deleted
    /// here.
    virtual int
    anyFrontFaceHit(
        Ray *rayRef,
        double minimumDistance,
        double *maximumDistanceRef,
        const GalerkinRayExclusions &exclusions,
        GalerkinVisibilityWorkspace *workspaceRef) const = 0;
};

#endif
