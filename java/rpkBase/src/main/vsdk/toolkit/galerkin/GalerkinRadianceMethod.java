package vsdk.toolkit.galerkin;

import java.util.ArrayList;
import java.util.Locale;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.color.toneMapping.ToneMap;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.elements.FaceColorTable;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.render.Potential;
import vsdk.toolkit.render.globalIllumination.galerkin.GalerkinSolver;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinDirectPotentials;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.scene.DirectPotentialTable;
import vsdk.toolkit.scene.RadianceHierarchyView;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.RadianceMethodAlgorithm;
import vsdk.toolkit.scene.Scene;

/**
Galerkin radiosity in RenderPark: the adapter between the RenderPark scene and
the GalerkinSolver of Vitral, with the following variants:
- With or without hierarchical refinement
- With or without clusters
- With Jacobi, Gauss-Seidel or South well iterations
- With potential-driven or not
It gives the solver the face table, the geometry table, the radiometry, the
direct potentials and the visibility query of the scene, and turns its
radiance into the colors of the faces and the radiance of the image.
*/
public final class GalerkinRadianceMethod extends RadianceMethod {
    private static final int STRING_LENGTH = 2000;

    // The faces of the scene as the solver sees them, filled by createPatchData
    private final GalerkinFaceTable faces;
    // The cluster hierarchy and the scene hierarchy as the solver sees them, filled by initialize
    private final GalerkinGeometryTable geometries;
    // The direct potentials of the faces, copied from the scene before each iteration
    private final GalerkinDirectPotentials directPotentials;
    // The solver's visibility query over the scene (created by initialize)
    private GalerkinSceneVisibility visibility;
    private ToneMappingContext toneMapOptions; // Not owned; set by initialize

    private final GalerkinSolver solver;
    private final GalerkinHierarchyView hierarchyView;

    public GalerkinRadianceMethod() {
        faces = new GalerkinFaceTable();
        geometries = new GalerkinGeometryTable();
        directPotentials = new GalerkinDirectPotentials();
        visibility = null;
        toneMapOptions = null;
        solver = new GalerkinSolver();
        hierarchyView = new GalerkinHierarchyView(solver.getState());
        className = RadianceMethodAlgorithm.GALERKIN;
        solver.setFaces(faces);
    }

    /** The solver: its state takes the options of the solve before initialize */
    public GalerkinSolver getSolver() {
        return solver;
    }

    @Override
    public RadianceHierarchyView getHierarchyView() {
        return hierarchyView;
    }

    /**
    Copies the inputs of the solve that the scene keeps up to date: its radiometry
    and the direct potentials of its faces
    */
    private void copyInputs(Scene scene) {
        solver.setRadiometry(GalerkinSceneTables.radiometry(scene));
        final DirectPotentialTable sceneDirectPotentials = scene.getDirectPotentials();
        final int numberOfFaces = sceneDirectPotentials != null ? sceneDirectPotentials.getNumberOfFaces() : 0;
        directPotentials.setNumberOfFaces(numberOfFaces);
        for ( int i = 0; i < numberOfFaces; i++ ) {
            directPotentials.set(i, sceneDirectPotentials.get(i));
        }
        if ( sceneDirectPotentials != null ) {
            directPotentials.setMaximums(sceneDirectPotentials.getMaximumPotential(), sceneDirectPotentials.getMaximumImportance());
        }
        else {
            directPotentials.setMaximums(0.0, 0.0);
        }
        solver.setDirectPotentials(directPotentials);
    }

    private void deleteVisibility() {
        solver.setVisibility(null, null);
        visibility = null;
    }

    /**
    Recomputes the color of a patch from its radiance (with the ambient radiance
    when the option is on)
    */
    private void recomputePatchColor(Scene scene, int patch) {
        final FaceColorTable faceColors = scene.getFaceColors();
        faceColors.set(patch, ToneMap.radianceToRgb(solver.getDisplayRadiance(patch), toneMapOptions));
        scene.getFace(patch).computeVertexColors(faceColors);
    }

    @Override
    public String getRadianceMethodName() {
        return "Galerkin";
    }

    /**
    Fills the geometry table of the solve from the cluster hierarchy and the
    geometries of the scene
    */
    private void buildGeometryTable(Scene scene) {
        geometries.clear();
        geometries.setClusterRoot(
            scene.clusteredRootGeometry != null ? GalerkinSceneTables.addGeometryNode(geometries, scene.clusteredRootGeometry) : -1);
        for ( int i = 0; scene.geometryList != null && i < scene.geometryList.size(); i++ ) {
            geometries.addToSceneWorld(GalerkinSceneTables.addGeometryNode(geometries, scene.geometryList.get(i)));
        }
        solver.setGeometries(geometries);
    }

    @Override
    public void initialize(Scene scene, ToneMappingContext inToneMapOptions) {
        hierarchyView.setScene(scene);
        toneMapOptions = inToneMapOptions;
        hierarchyView.setToneMapping(inToneMapOptions);
        deleteVisibility();
        visibility = new GalerkinSceneVisibility(scene);
        solver.setVisibility(visibility, GalerkinSceneVisibility.newSceneWorkspace());
        copyInputs(scene);
        if ( toneMapOptions == null ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "GalerkinRadianceMethod::initialize", "Tone mapping context not provided");
        }

        buildGeometryTable(scene);
        solver.initialize();

        for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
            recomputePatchColor(scene, faces.getFaceInOrder(i));
        }
    }

    @Override
    public boolean doStep(Scene scene, boolean backfaceCulling, double epsilon) {
        if ( solver.getIterationNumber() < 0 ) {
            return solver.doStep(false, epsilon); // Reports the solver is not initialized
        }

        // Input: the direct potentials of the faces, recomputed for the first
        // iteration and after each change of the camera of an importance-driven
        // solve, and the radiometry of the scene
        final boolean directPotentialsUpdated = solver.getState().getImportanceDriven() != 0
            && ( solver.getIterationNumber() < 1 || scene.isCameraChanged() );
        if ( directPotentialsUpdated ) {
            Potential.updateDirectPotential(scene, backfaceCulling, epsilon);
            scene.acceptCameraChange();
        }
        copyInputs(scene);

        final boolean done = solver.doStep(directPotentialsUpdated, epsilon);

        // Output: the colors of the faces, from the radiance of the solution
        if ( solver.isRadianceChanged() ) {
            for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
                recomputePatchColor(scene, faces.getFaceInOrder(i));
            }
            solver.acknowledgeRadianceChange();
        }
        return done;
    }

    @Override
    public void terminate(ArrayList<Patch> scenePatches) {
        solver.terminate();
        faces.clear();
        geometries.clear();
        deleteVisibility();
    }

    @Override
    public ColorRgb getRadiance(
        CameraRaySampler camera,
        Patch patch,
        double u,
        double v,
        Vector3Dd dir,
        boolean smoothShading,
        double epsilon)
    {
        return solver.radianceAt(patch.getFaceIndex(), u, v);
    }

    /**
    Adds the face of the patch to the face table of the solve (its geometry, its
    diffuse reflectance and emittance, whether it is a light source and its
    twin) and creates its top-level element. The elements are the solver's own,
    shown through the hierarchy view: nothing is bound in the scene's
    RadianceElementTable
    */
    @Override
    public RpkElement createPatchData(Patch patch) {
        GalerkinSceneTables.addFace(faces, patch);
        solver.setFaces(faces);
        solver.createTopLevelElement(patch.getFaceIndex());
        return null;
    }

    @Override
    public void destroyPatchData(Patch patch) {
        if ( patch != null ) {
            solver.destroyTopLevelElement(patch.getFaceIndex());
        }
    }

    @Override
    public String getStats() {
        final GalerkinState galerkinState = solver.getState();
        StringBuilder stats = new StringBuilder(STRING_LENGTH);
        stats.append("Galerkin Radiosity Statistics:\n\n");
        stats.append(String.format(Locale.US, "Iteration nr: %d\n", galerkinState.getIterationNumber()));
        stats.append(String.format(Locale.US, "Nr. elements: %d\n", GalerkinElement.getNumberOfElements()));
        stats.append(String.format(Locale.US, "clusters: %d\n", GalerkinElement.getNumberOfClusters()));
        stats.append(String.format(Locale.US, "surface elements: %d\n", GalerkinElement.getNumberOfSurfaceElements()));
        stats.append(String.format(Locale.US, "Nr. interactions: %d\n", Interaction.getNumberOfInteractions()));
        stats.append(String.format(Locale.US, "cluster to cluster: %d\n", Interaction.getNumberOfClusterToClusterInteractions()));
        stats.append(String.format(Locale.US, "cluster to surface: %d\n", Interaction.getNumberOfClusterToSurfaceInteractions()));
        stats.append(String.format(Locale.US, "surface to cluster: %d\n", Interaction.getNumberOfSurfaceToClusterInteractions()));
        stats.append(String.format(Locale.US, "surface to surface: %d\n", Interaction.getNumberOfSurfaceToSurfaceInteractions()));
        stats.append(String.format(Locale.US, "shadow hits: %d\n", galerkinState.getShadowStatistics().getShadowRays()));
        stats.append(String.format(Locale.US, "shadow hits cached: %d\n", galerkinState.getShadowStatistics().getShadowCacheHits()));
        stats.append(String.format(Locale.US, "CPU time: %g secs\n", galerkinState.getCpuSeconds()));
        stats.append(String.format(Locale.US, "Clustered: %d\n", galerkinState.getClustered()));
        stats.append(String.format(Locale.US, "Importance driven: %d\n", galerkinState.getImportanceDriven()));
        return stats.toString();
    }
}
