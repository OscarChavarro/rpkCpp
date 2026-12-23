package vsdk.toolkit.galerkin;

import java.util.ArrayList;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.PatchRadiometry;
import vsdk.toolkit.environment.geometry.patchHierarchy.GeometryClassId;
import vsdk.toolkit.environment.geometry.patchHierarchy.RpkGeometry;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryNodeKind;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRadiometry;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.scene.SceneRadiometry;

/**
Turns the RenderPark scene into the inputs of the Galerkin solvers of Vitral
(the hierarchical one and the discontinuity meshing one): the rows of the
face table, the nodes of the geometry table and the radiometry. The face
index of a patch is its row in the face table.
*/
public final class GalerkinSceneTables {
    private GalerkinSceneTables() {
    }

    /**
    Adds the face of the patch to the table: its geometry, its diffuse
    reflectance and emittance, whether it is a light source and its twin
    */
    public static void addFace(GalerkinFaceTable faces, Patch patch) {
        final PhongMaterial material = patch.getMaterial();
        faces.addFace(
            patch.getFaceIndex(),
            patch.getFace(),
            PatchRadiometry.averageNormalAlbedo(patch, ScatteringComponent.REFLECTION_DIFFUSE),
            PatchRadiometry.averageEmittance(patch, ScatteringComponent.DIFFUSE),
            material != null && material.hasEmission(),
            patch.getTwin() != null ? patch.getTwin().getFaceIndex() : -1);
    }

    /**
    Adds the node of a geometry and, depth first, the nodes of its children to
    the table, and returns the node: an aggregate for a Compound, a face set for
    a PatchSet (or a geometry of another class, without faces), a mesh for a
    MeshSurface
    */
    public static int addGeometryNode(GalerkinGeometryTable table, RpkGeometry geometry) {
        GalerkinGeometryNodeKind kind = GalerkinGeometryNodeKind.FACE_SET;
        if ( geometry.isCompound() ) {
            kind = GalerkinGeometryNodeKind.AGGREGATE;
        }
        else if ( geometry.className == GeometryClassId.SURFACE_MESH ) {
            kind = GalerkinGeometryNodeKind.MESH;
        }
        final int node = table.addNode(
            kind,
            geometry.bounded,
            geometry.getBoundingBox(),
            geometry.getFirstFaceIndex(),
            geometry.getLastFaceIndex());

        ArrayList<Integer> items = new ArrayList<>();
        if ( kind == GalerkinGeometryNodeKind.AGGREGATE ) {
            final ArrayList<RpkGeometry> children = RpkGeometry.primitiveListCopy(geometry);
            for ( int i = 0; children != null && i < children.size(); i++ ) {
                items.add(addGeometryNode(table, children.get(i)));
            }
        }
        else {
            final ArrayList<Patch> patches = RpkGeometry.patchListReference(geometry);
            for ( int i = 0; patches != null && i < patches.size(); i++ ) {
                items.add(patches.get(i).getFaceIndex());
            }
        }
        table.setItems(node, items);
        return node;
    }

    public static GalerkinRadiometry radiometry(Scene scene) {
        final SceneRadiometry sceneRadiometry = scene.getRadiometry();
        return new GalerkinRadiometry(
            sceneRadiometry.getTotalArea(),
            sceneRadiometry.getMaxSelfEmittedRadiance(),
            sceneRadiometry.getMaxSelfEmittedPower(),
            sceneRadiometry.getEstimatedAverageRadiance());
    }
}
