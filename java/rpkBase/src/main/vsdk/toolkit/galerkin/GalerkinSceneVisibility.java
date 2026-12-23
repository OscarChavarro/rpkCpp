package vsdk.toolkit.galerkin;

import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RayExclusionSet;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinRayExclusions;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.scene.SceneQueryWorkspace;

/**
RenderPark's implementation of the Galerkin visibility query: the scene's
SceneQuery, with the face table of the solver being the scene's face table
(face i of one is face i of the other). Exclusions by face index become the
RayExclusionSet of the scene's faces, so the query tests exactly what it
tested before the solver was decoupled from the scene.

Shared, read-only after construction: it reads the scene's query at each
call, so it serves for as long as the scene lives.
*/
public final class GalerkinSceneVisibility extends GalerkinVisibilityQuery {
    private final Scene scene;

    public GalerkinSceneVisibility(Scene inScene) {
        scene = inScene;
    }

    /** A workspace standing for the scene's own */
    public static GalerkinVisibilityWorkspace newSceneWorkspace() {
        return new GalerkinSceneVisibilityWorkspace(null);
    }

    @Override
    public GalerkinVisibilityWorkspace newWorkspace() {
        return new GalerkinSceneVisibilityWorkspace(new SceneQueryWorkspace(scene.getSceneQuery()));
    }

    @Override
    public int anyFrontFaceHit(
        Ray ray,
        double minimumDistance,
        double[] maximumDistance,
        GalerkinRayExclusions exclusions,
        GalerkinVisibilityWorkspace workspace)
    {
        // Only GalerkinSceneVisibility creates the workspaces it is given
        final GalerkinSceneVisibilityWorkspace sceneWorkspace = (GalerkinSceneVisibilityWorkspace)workspace;
        SceneQueryWorkspace sceneQueryWorkspace = sceneWorkspace.getSceneQueryWorkspace();
        if ( sceneQueryWorkspace == null ) {
            sceneQueryWorkspace = scene.getSceneQueryWorkspace();
        }

        // The two classes exclude the same number of faces (MAX_EXCLUDED_PATCHES)
        final Patch[] face = sceneWorkspace.getExcludedFaces();
        for ( int i = 0; i < RayExclusionSet.MAX_EXCLUDED_PATCHES; i++ ) {
            final int faceIndex = exclusions.getExcludedFace(i);
            face[i] = faceIndex >= 0 ? scene.getFace(faceIndex) : null;
        }
        final RayExclusionSet sceneExclusions = new RayExclusionSet(
            face[0],
            face[1],
            face[2],
            face[3],
            null,
            exclusions.getExcludedFirstFace1(),
            exclusions.getExcludedLastFace1(),
            null,
            exclusions.getExcludedFirstFace2(),
            exclusions.getExcludedLastFace2());

        final RpkRayHit hitStore = sceneWorkspace.getHitStore();
        final RpkRayHit hit = scene.getSceneQuery().intersect(
            ray,
            minimumDistance,
            maximumDistance,
            RayHitFlag.FRONT | RayHitFlag.ANY,
            hitStore,
            sceneExclusions,
            sceneQueryWorkspace);
        return hit != null ? hit.getPatch().getFaceIndex() : -1;
    }
}
