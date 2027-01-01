package vsdk.toolkit.scene;

import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.environment.geometry.element.PlanarFaceTable;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndexWorkspace;
import vsdk.toolkit.environment.scene.PreparedScene;

/**
Per-query scratch of a SceneQuery: the workspace of its index and optional ray
statistics, where RayTools counts the rays traced with this workspace.

Workspace: mutable, owned by one caller and passed explicitly on every
SceneQuery.intersect call.

Java adaptation: it also keeps the face test that the C++ port builds on the
stack for every query.
*/
public final class SceneQueryWorkspace {
    private final SpatialIndexWorkspace indexWorkspace; // Owned
    private SceneFaceRayTest faceRayTest;
    private RenderRayStatistics rayStatistics; // Optional, owned by the caller

    public SceneQueryWorkspace(SceneQuery query) {
        indexWorkspace = new SpatialIndexWorkspace(query.getPreparedScene().getWorkspaceSize());
        faceRayTest = null;
        rayStatistics = null;
    }

    public SpatialIndexWorkspace getIndexWorkspace() {
        return indexWorkspace;
    }

    public void setRayStatistics(RenderRayStatistics statistics) {
        rayStatistics = statistics;
    }

    public RenderRayStatistics getRayStatistics() {
        return rayStatistics;
    }

    SceneFaceRayTest getFaceRayTest(Scene scene, PreparedScene preparedScene, PlanarFaceTable faces) {
        if (faceRayTest == null) {
            faceRayTest = new SceneFaceRayTest(scene, preparedScene, faces, null, 0, null);
        }
        return faceRayTest;
    }
}
