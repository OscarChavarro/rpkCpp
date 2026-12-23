#ifndef __GALERKIN_SCENE_VISIBILITY__
#define __GALERKIN_SCENE_VISIBILITY__

#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"

/**
The workspace of a GalerkinSceneVisibility: a SceneQueryWorkspace of its own,
or none, standing for the scene's own workspace (the one of the serial
solver).

Workspace: mutable, owned by one thread at a time.
*/
class GalerkinSceneVisibilityWorkspace final : public GalerkinVisibilityWorkspace {
  private:
    SceneQueryWorkspace *sceneQueryWorkspace; // Owned, nullptr for the scene's own

  public:
    explicit GalerkinSceneVisibilityWorkspace(SceneQueryWorkspace *inSceneQueryWorkspace);
    ~GalerkinSceneVisibilityWorkspace() final;

    /** nullptr when the workspace stands for the scene's own */
    SceneQueryWorkspace *getSceneQueryWorkspace() const;
};

/**
RenderPark's implementation of the Galerkin visibility query: the scene's
SceneQuery, with the face table of the solver being the scene's face table
(face i of one is face i of the other). Exclusions by face index become the
RayExclusionSet of the scene's faces, so the query tests exactly what it
tested before the solver was decoupled from the scene.

Shared, read-only after construction: it reads the scene's query at each
call, so it serves for as long as the scene lives.
*/
class GalerkinSceneVisibility final : public GalerkinVisibilityQuery {
  private:
    const Scene *scene;

  public:
    explicit GalerkinSceneVisibility(const Scene *inScene);
    ~GalerkinSceneVisibility() final;

    /** A workspace standing for the scene's own; the caller owns it */
    static GalerkinVisibilityWorkspace *newSceneWorkspace();

    GalerkinVisibilityWorkspace *newWorkspace() const final;

    int
    anyFrontFaceHit(
        Ray *ray,
        double minimumDistance,
        double *maximumDistance,
        const GalerkinRayExclusions &exclusions,
        GalerkinVisibilityWorkspace *workspace) const final;
};

#endif
