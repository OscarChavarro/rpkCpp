package vsdk.toolkit.galerkin;

import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RayExclusionSet;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;
import vsdk.toolkit.scene.SceneQueryWorkspace;

/**
The workspace of a GalerkinSceneVisibility: a SceneQueryWorkspace of its own,
or none, standing for the scene's own workspace (the one of the serial
solver).

Workspace: mutable, owned by one thread at a time.

Java adaptation: the hit record and the excluded faces that the C++ query
keeps on the stack live here, so a query allocates neither.
*/
public final class GalerkinSceneVisibilityWorkspace extends GalerkinVisibilityWorkspace {
    private final SceneQueryWorkspace sceneQueryWorkspace; // Null for the scene's own
    private final RpkRayHit hitStore;
    private final Patch[] excludedFaces;

    public GalerkinSceneVisibilityWorkspace(SceneQueryWorkspace inSceneQueryWorkspace) {
        sceneQueryWorkspace = inSceneQueryWorkspace;
        hitStore = new RpkRayHit();
        excludedFaces = new Patch[RayExclusionSet.MAX_EXCLUDED_PATCHES];
    }

    /** null when the workspace stands for the scene's own */
    public SceneQueryWorkspace getSceneQueryWorkspace() {
        return sceneQueryWorkspace;
    }

    public RpkRayHit getHitStore() {
        return hitStore;
    }

    public Patch[] getExcludedFaces() {
        return excludedFaces;
    }
}
