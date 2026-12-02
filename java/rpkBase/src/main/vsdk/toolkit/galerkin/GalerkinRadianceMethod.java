/**
Galerkin radiosity, with the following variants:
- With or without hierarchical refinement
- With or without clusters
- With Jacobi, Gauss-Seidel or South well iterations
- With potential-driven or not
*/

package vsdk.toolkit.galerkin;

import vsdk.toolkit.environment.geometry.elements.FaceColorTable;
import vsdk.toolkit.scene.DirectPotentialTable;
import java.util.ArrayList;
import java.util.Locale;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.material.RendererConfiguration;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.statistics.Statistics;
import vsdk.toolkit.material.BsdfComponent;
import vsdk.toolkit.material.XxdfComponentFlag;
import vsdk.toolkit.numericalAnalysis.PatchVisitor;
import vsdk.toolkit.galerkin.processing.ClusterCreationStrategy;
import vsdk.toolkit.galerkin.processing.GatheringClusteredStrategy;
import vsdk.toolkit.galerkin.processing.GatheringSimpleStrategy;
import vsdk.toolkit.galerkin.processing.GatheringStrategy;
import vsdk.toolkit.galerkin.processing.ScratchVisibilityStrategy;
import vsdk.toolkit.galerkin.processing.ShootingStrategy;
import vsdk.toolkit.scene.Camera;
import vsdk.toolkit.scene.RadianceHierarchyView;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.RadianceMethodAlgorithm;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.environment.geometry.elements.Element;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMap;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

public final class GalerkinRadianceMethod extends RadianceMethod {
    private static final int STRING_LENGTH = 2000;
    private static final int ALL_XXDF_COMPONENTS =
        XxdfComponentFlag.DIFFUSE_COMPONENT
            | XxdfComponentFlag.GLOSSY_COMPONENT
            | XxdfComponentFlag.SPECULAR_COMPONENT;
    private static final int ALL_BSDF_COMPONENTS =
        BsdfComponent.BRDF_DIFFUSE_COMPONENT
            | BsdfComponent.BRDF_GLOSSY_COMPONENT
            | BsdfComponent.BRDF_SPECULAR_COMPONENT
            | BsdfComponent.BTDF_DIFFUSE_COMPONENT
            | BsdfComponent.BTDF_GLOSSY_COMPONENT
            | BsdfComponent.BTDF_SPECULAR_COMPONENT;

    private GatheringStrategy gatheringStrategy;
    private final GalerkinHierarchyView hierarchyView;

    public static GalerkinState galerkinState = new GalerkinState();

    public static void freeMemory() {
        ScratchVisibilityStrategy.scratchTerminate(GalerkinRadianceMethod.galerkinState);
    }

    /**
    Recomputes the color of a patch using ambient radiance term, ... if requested for
    */
    public static void recomputePatchColor(Patch patch, FaceColorTable faceColors) {
        GalerkinElement element = galerkinState.topLevelElement(patch);
        ColorRgb reflectivity = element.getRd().toColorRgb();
        ColorRgb radVis = new ColorRgb();

        // Compute the patches color based on its radiance + ambient radiance if desired
        if ( galerkinState.useAmbientRadiance != 0 ) {
            radVis = reflectivity.multiply(galerkinState.ambientRadiance);
            radVis = radVis.add(element.getRadiance()[0].toColorRgb());
            faceColors.set(patch.getFaceIndex(), ToneMap.radianceToRgb(radVis, galerkinState.toneMapOptions));
        }
        else {
            faceColors.set(patch.getFaceIndex(), ToneMap.radianceToRgb(element.getRadiance()[0].toColorRgb(), galerkinState.toneMapOptions));
        }
        patch.computeVertexColors(faceColors);
    }

    public GalerkinRadianceMethod() {
        gatheringStrategy = null;
        hierarchyView = new GalerkinHierarchyView(galerkinState);
        className = RadianceMethodAlgorithm.GALERKIN;
    }

    @Override
    public RadianceHierarchyView getHierarchyView() {
        return hierarchyView;
    }

    @Override
    public String getRadianceMethodName() {
        return "Galerkin";
    }

    public void setStrategy() {
        if ( galerkinState.clustered != 0 ) {
            gatheringStrategy = new GatheringClusteredStrategy();
        }
        else {
            gatheringStrategy = new GatheringSimpleStrategy();
        }
    }

    @Override
    public void parseOptions(int[] argc, String[] argv) {
        if ( argc != null || argv != null ) {
            // Nothing to parse in this migration step.
        }
    }

    private static void patchInit(Patch patch, DirectPotentialTable directPotentials, FaceColorTable faceColors) {
        if ( galerkinState.useConstantRadiance != 0 ) {
            // See Neumann et-al, "The Constant Radiosity Step", Euro-graphics Rendering Workshop
            // '95, Dublin, Ireland, June 1995, p 336-344
            if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
                galerkinState.topLevelElement(patch).getUnShotRadiance()[0].set(
                    galerkinState.topLevelElement(patch).getRadiance()[0].subtract(galerkinState.constantRadiance));
            }
        }
        else {
            galerkinState.topLevelElement(patch).getRadiance()[0].set(galerkinState.topLevelElement(patch).getEd());
            if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
                galerkinState.topLevelElement(patch).getUnShotRadiance()[0].set(galerkinState.topLevelElement(patch).getRadiance()[0]);
            }
        }

        if ( galerkinState.importanceDriven != 0 ) {
            switch ( galerkinState.galerkinIterationMethod ) {
                case GAUSS_SEIDEL:
                case JACOBI:
                case PARALLEL_JACOBI:
                    galerkinState.topLevelElement(patch).setPotential(directPotentials.get(patch.getFaceIndex()));
                    break;
                case SOUTH_WELL:
                    galerkinState.topLevelElement(patch).setPotential(directPotentials.get(patch.getFaceIndex()));
                    galerkinState.topLevelElement(patch).setUnShotPotential(directPotentials.get(patch.getFaceIndex()));
                    break;
                default:
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "patchInit", "Invalid iteration method");
            }
        }

        recomputePatchColor(patch, faceColors);
    }

    @Override
    public void initialize(Scene scene, ToneMappingContext toneMapOptions) {
        galerkinState.setRadianceElements(scene.getRadianceElements());
        galerkinState.toneMapOptions = toneMapOptions;
        if ( galerkinState.toneMapOptions == null ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "GalerkinRadianceMethod::initialize", "Tone mapping context not provided");
        }

        galerkinState.iterationNumber = 0;
        galerkinState.cpuSeconds = 0.0;

        GalerkinElement.initializeBasis();
        galerkinState.prepareLinks();

        // Copies by value, as C++ (Java ColorRgb is immutable, so a copy is
        // only explicit here: later updates replace the state's colours)
        final ColorRgb estimatedAverageRadiance = Statistics.instance().radiance.estimatedAverageRadiance;
        galerkinState.constantRadiance = new ColorRgb(estimatedAverageRadiance.getR(), estimatedAverageRadiance.getG(), estimatedAverageRadiance.getB());
        if ( galerkinState.useConstantRadiance != 0 ) {
            galerkinState.ambientRadiance = new ColorRgb(0.0, 0.0, 0.0);
        }
        else {
            galerkinState.ambientRadiance = new ColorRgb(estimatedAverageRadiance.getR(), estimatedAverageRadiance.getG(), estimatedAverageRadiance.getB());
        }

        for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
            patchInit(scene.patchList.get(i), scene.getDirectPotentials(), scene.getFaceColors());
        }

        galerkinState.topCluster = ClusterCreationStrategy.createClusterHierarchy(
            scene.clusteredRootGeometry,
            galerkinState);

        // Create a scratch software renderer for various operations on clusters
        if ( galerkinState.clusteringStrategy == GalerkinClusteringStrategy.Z_VISIBILITY ) {
            ScratchVisibilityStrategy.scratchInit(galerkinState);
        }
    }

    @Override
    public boolean doStep(Scene scene, RendererConfiguration renderOptions, double epsilon) {
        if ( galerkinState.iterationNumber < 0 ) {
            Logger.reportMessage(this, Logger.ERROR, "doGalerkinOneStep", "method not initialized");
            return true; // Done, don't continue!
        }

        galerkinState.iterationNumber++;
        galerkinState.lastClock = System.nanoTime();

        // And now the real work
        boolean done;

        switch ( galerkinState.galerkinIterationMethod ) {
            case JACOBI:
            case PARALLEL_JACOBI:
            case GAUSS_SEIDEL:
                done = gatheringStrategy.doGatheringIteration(scene, galerkinState, renderOptions, epsilon);
                break;
            case SOUTH_WELL:
                done = ShootingStrategy.doShootingStep(scene, galerkinState, renderOptions, epsilon);
                break;
            default:
                Logger.reportMessage(this, Logger.FATAL_ERROR, "doGalerkinOneStep", String.format("Invalid iteration method %s\n", galerkinState.galerkinIterationMethod));
                done = true;
                break;
        }

        updateCpuSecs();
        return done;
    }

    /**
Disposes of the cluster hierarchy
*/
    private static void galerkinDestroyClusterHierarchy(GalerkinElement clusterElement) {
        if ( clusterElement == null || !clusterElement.isCluster() ) {
            return;
        }

        for ( int i = 0;
              clusterElement.getIrregularSubElements() != null && i < clusterElement.getIrregularSubElements().size();
              i++ ) {
            galerkinDestroyClusterHierarchy((GalerkinElement)clusterElement.getIrregularSubElements().get(i));
        }
        clusterElement.destroy();
    }

    @Override
    public void terminate(ArrayList<Patch> scenePatches) {
        if ( galerkinState.clusteringStrategy == GalerkinClusteringStrategy.Z_VISIBILITY ) {
            ScratchVisibilityStrategy.scratchTerminate(galerkinState);
        }

        if ( galerkinState.topCluster != null ) {
            galerkinDestroyClusterHierarchy(galerkinState.topCluster);
            galerkinState.topCluster = null;
        }
    }

    private static void updateCpuSecs() {
        final long t = System.nanoTime();
        galerkinState.cpuSeconds += (double)((double)(t - galerkinState.lastClock) / 1000000000.0);
        galerkinState.lastClock = t;
    }

    private ColorRgb computePatchRadiance(Patch patch, double u, double v) {
        if ( patch.getFace().hasJacobian() ) {
            double[] uu = new double[] {u};
            double[] vv = new double[] {v};
            patch.biLinearToUniform(uu, vv);
            u = uu[0];
            v = vv[0];
        }

        GalerkinElement topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
        double[] uu = new double[] {u};
        double[] vv = new double[] {v};
        GalerkinElement leaf = topLevelElement.regularLeafAtPoint(uu, vv);
        ColorRgb rad = vsdk.toolkit.galerkin.GalerkinBasis.radianceAtPoint(leaf, leaf.getRadiance(), uu[0], vv[0]);

        if ( galerkinState.useAmbientRadiance != 0 ) {
            // Add ambient radiance
            ColorRgb reflectivity = galerkinState.topLevelElement(patch).getRd().toColorRgb();
            ColorRgb ambientRadiance = new ColorRgb();
            ambientRadiance = reflectivity.multiply(galerkinState.ambientRadiance);
            rad = rad.add(ambientRadiance);
        }

        return rad;
    }

    @Override
    public ColorRgb getRadiance(
        Camera camera,
        Patch patch,
        double u,
        double v,
        Vector3Dd dir,
        RendererConfiguration renderOptions,
        double epsilon)
    {
        if ( camera != null || dir != null || renderOptions != null ) {
            // Parameters intentionally unused in this method.
        }
        return computePatchRadiance(patch, u, v);
    }

    @Override
    public Element createPatchData(Patch patch) {
        return new GalerkinElement(patch, galerkinState);
    }

    @Override
    public void destroyPatchData(Patch patch) {
        // Java: the garbage collector disposes of the element once the table
        // drops it; destroy gives back its link rows and leaves the registry
        if ( patch == null ) {
            return;
        }
        if ( galerkinState.getRadianceElements() != null ) {
            // C++ deletes the element (deleting a null pointer does nothing)
            final Element element = galerkinState.getRadianceElements().get(patch.getFaceIndex());
            if ( element != null ) {
                ((GalerkinElement)element).destroy();
            }
        }
    }

    @Override
    public String getStats() {
        StringBuilder stats = new StringBuilder(STRING_LENGTH);
        stats.append("Galerkin Radiosity Statistics:\n\n");
        stats.append(String.format(Locale.US, "Iteration nr: %d\n", galerkinState.iterationNumber));
        stats.append(String.format(Locale.US, "Nr. elements: %d\n", GalerkinElement.getNumberOfElements()));
        stats.append(String.format(Locale.US, "clusters: %d\n", GalerkinElement.getNumberOfClusters()));
        stats.append(String.format(Locale.US, "surface elements: %d\n", GalerkinElement.getNumberOfSurfaceElements()));
        stats.append(String.format(Locale.US, "Nr. interactions: %d\n", Interaction.getNumberOfInteractions()));
        stats.append(String.format(Locale.US, "cluster to cluster: %d\n", Interaction.getNumberOfClusterToClusterInteractions()));
        stats.append(String.format(Locale.US, "cluster to surface: %d\n", Interaction.getNumberOfClusterToSurfaceInteractions()));
        stats.append(String.format(Locale.US, "surface to cluster: %d\n", Interaction.getNumberOfSurfaceToClusterInteractions()));
        stats.append(String.format(Locale.US, "surface to surface: %d\n", Interaction.getNumberOfSurfaceToSurfaceInteractions()));
        stats.append(String.format(Locale.US, "shadow hits: %d\n", Statistics.instance().shadow.numberOfShadowRays));
        stats.append(String.format(Locale.US, "shadow hits cached: %d\n", Statistics.instance().shadow.numberOfShadowCacheHits));
        stats.append(String.format(Locale.US, "CPU time: %g secs\n", galerkinState.cpuSeconds));
        stats.append(String.format(Locale.US, "Clustered: %d\n", galerkinState.clustered));
        stats.append(String.format(Locale.US, "Importance driven: %d\n", galerkinState.importanceDriven));
        return stats.toString();
    }
}
