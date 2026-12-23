#include "vsdk/toolkit/environment/geometry/elements/RayExclusionSet.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"
#include "vsdk/toolkit/galerkin/GalerkinSceneVisibility.h"

GalerkinSceneVisibilityWorkspace::GalerkinSceneVisibilityWorkspace(SceneQueryWorkspace *inSceneQueryWorkspace):
    sceneQueryWorkspace(inSceneQueryWorkspace)
{
}

GalerkinSceneVisibilityWorkspace::~GalerkinSceneVisibilityWorkspace() {
    delete sceneQueryWorkspace;
    sceneQueryWorkspace = NULL;
}

SceneQueryWorkspace *
GalerkinSceneVisibilityWorkspace::getSceneQueryWorkspace() const {
    return sceneQueryWorkspace;
}

GalerkinSceneVisibility::GalerkinSceneVisibility(const Scene *inScene): scene(inScene) {
}

GalerkinSceneVisibility::~GalerkinSceneVisibility() {
}

GalerkinVisibilityWorkspace *
GalerkinSceneVisibility::newSceneWorkspace() {
    return new GalerkinSceneVisibilityWorkspace(NULL);
}

GalerkinVisibilityWorkspace *
GalerkinSceneVisibility::newWorkspace() const {
    return new GalerkinSceneVisibilityWorkspace(new SceneQueryWorkspace(*scene->getSceneQuery()));
}

int
GalerkinSceneVisibility::anyFrontFaceHit(
    Ray *ray,
    const double minimumDistance,
    double *maximumDistance,
    const GalerkinRayExclusions &exclusions,
    GalerkinVisibilityWorkspace *workspace) const
{
    // Only GalerkinSceneVisibility creates the workspaces it is given
    const GalerkinSceneVisibilityWorkspace *sceneWorkspace = (const GalerkinSceneVisibilityWorkspace *)workspace;
    SceneQueryWorkspace *sceneQueryWorkspace = sceneWorkspace->getSceneQueryWorkspace();
    if ( sceneQueryWorkspace == NULL ) {
        sceneQueryWorkspace = scene->getSceneQueryWorkspace();
    }

    // The two classes exclude the same number of faces (MAX_EXCLUDED_PATCHES)
    const Patch *face[MAX_EXCLUDED_PATCHES];
    int i;
    for ( i = 0; i < MAX_EXCLUDED_PATCHES; i++ ) {
        const int faceIndex = exclusions.getExcludedFace(i);
        face[i] = faceIndex >= 0 ? scene->getFace(faceIndex) : (const Patch *)NULL;
    }
    const RayExclusionSet sceneExclusions(
        face[0],
        face[1],
        face[2],
        face[3],
        NULL,
        exclusions.getExcludedFirstFace1(),
        exclusions.getExcludedLastFace1(),
        NULL,
        exclusions.getExcludedFirstFace2(),
        exclusions.getExcludedLastFace2());

    RpkRayHit hitStore;
    const RpkRayHit *hit = scene->getSceneQuery()->intersect(
        ray,
        minimumDistance,
        maximumDistance,
        FRONT | ANY,
        &hitStore,
        sceneExclusions,
        sceneQueryWorkspace);
    return hit != NULL ? hit->getPatch()->getFaceIndex() : -1;
}
