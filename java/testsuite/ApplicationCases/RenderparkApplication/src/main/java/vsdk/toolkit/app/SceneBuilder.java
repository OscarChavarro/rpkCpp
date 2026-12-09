package vsdk.toolkit.app;

import java.io.File;
import java.io.FileInputStream;
import java.util.ArrayList;
import java.util.Locale;
import vsdk.toolkit.app.options.OptionsGroupCore;
import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.mgf.MgfFileIncludeResolver;
import vsdk.toolkit.io.geometry.mgf.MgfReader;
import vsdk.toolkit.io.geometry.mgf.MgfReaderConfiguration;
import vsdk.toolkit.io.mgfRpk.MgfRpkSceneBuilder;
import vsdk.toolkit.skin.MeshSurfaceVisitor;
import vsdk.toolkit.environment.geometry.elements.PatchVisitor;
import vsdk.toolkit.scene.Background;
import vsdk.toolkit.scene.PatchClusterOctreeNode;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneRadiometry;
import vsdk.toolkit.skin.Compound;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.skin.GeometryClassId;
import vsdk.toolkit.skin.MeshSurface;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

public final class SceneBuilder {
    private SceneBuilder() {
    }

    private static void sceneBuilderPatchAccumulateStats(
        Patch patch,
        double[] powerSum,
        double[] reflectivitySum,
        double[] totalArea,
        ColorRgb[] maxSelfEmittedRadiance,
        ColorRgb[] maxSelfEmittedPower)
    {
        final ColorRgb E = PatchVisitor.averageEmittance(patch, ScatteringComponent.ALL);
        final ColorRgb R = PatchVisitor.averageNormalAlbedo(patch, ScatteringComponent.SCATTERING_ALL);
        final double area = patch.getArea();
        final ColorRgb power = new ColorRgb(area * E.getR(), area * E.getG(), area * E.getB());

        totalArea[0] += patch.getArea();
        powerSum[0] += power.getR();
        powerSum[1] += power.getG();
        powerSum[2] += power.getB();
        reflectivitySum[0] += area * R.getR();
        reflectivitySum[1] += area * R.getG();
        reflectivitySum[2] += area * R.getB();
        maxSelfEmittedRadiance[0] = E.multiply(1.0 / (double)Math.PI).maximum(maxSelfEmittedRadiance[0]);
        maxSelfEmittedPower[0] = power.maximum(maxSelfEmittedPower[0]);
    }

    private static void sceneBuilderComputeStats(Scene scene) {
        Vector3Dd zero = new Vector3Dd(0, 0, 0);
        double[] powerSum = new double[] {0.0, 0.0, 0.0};
        double[] reflectivitySum = new double[] {0.0, 0.0, 0.0};

        double[] totalArea = new double[] {0.0};
        ColorRgb[] maxSelfEmittedRadiance = new ColorRgb[] {new ColorRgb(0.0, 0.0, 0.0)};
        ColorRgb[] maxSelfEmittedPower = new ColorRgb[] {new ColorRgb(0.0, 0.0, 0.0)};

        // Accumulate
        for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
            SceneBuilder.sceneBuilderPatchAccumulateStats(
                scene.patchList.get(i),
                powerSum,
                reflectivitySum,
                totalArea,
                maxSelfEmittedRadiance,
                maxSelfEmittedPower);
        }

        // Averages
        ColorRgb totalEmittedPower = new ColorRgb(powerSum[0], powerSum[1], powerSum[2]);
        final ColorRgb reflectivity = new ColorRgb(reflectivitySum[0], reflectivitySum[1], reflectivitySum[2]).scaleInverse(totalArea[0]);
        final ColorRgb averageAbsorption = new ColorRgb(1.0 - reflectivity.getR(), 1.0 - reflectivity.getG(), 1.0 - reflectivity.getB());
        ColorRgb estimatedAverageRadiance = totalEmittedPower.scaleInverse((double)Math.PI * totalArea[0]);

        // Include background radiation
        final ColorRgb BP = Background.backgroundPower(scene.background, zero).multiply(1.0 / (4.0 * (double)Math.PI));
        totalEmittedPower = totalEmittedPower.add(BP);
        estimatedAverageRadiance = estimatedAverageRadiance.add(BP).divide(averageAbsorption);

        scene.setRadiometry(new SceneRadiometry(
            totalArea[0],
            maxSelfEmittedRadiance[0],
            maxSelfEmittedPower[0],
            totalEmittedPower,
            estimatedAverageRadiance,
            reflectivity));
    }

    /**
Adds the background to the global light source patch list
*/
    private static void sceneBuilderAddBackgroundToLightSourceList(Scene scene) {
        if ( scene.background != null && scene.background.bkgPatch != null ) {
            scene.lightSourcePatchList.add(scene.background.bkgPatch);
        }
    }

    /**
Adds the patch to the global light source patch list if the patch is on
a light source (i.e. when the patch has a material and it emits)
*/
    private static void sceneBuilderAddPatchToLightSourceListIfLightSource(ArrayList<Patch> lights, Patch patch) {
        if ( patch != null
             && patch.getMaterial() != null
             && patch.getMaterial().hasEmission() ) {
            lights.add(patch);
        }
    }

    /**
Build the global light source patch list
*/
    private static void sceneBuilderFillLightSourcePatchList(Scene scene) {
        ArrayList<Patch> lights = new ArrayList<>();

        for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
            SceneBuilder.sceneBuilderAddPatchToLightSourceListIfLightSource(lights, scene.patchList.get(i));
        }

        SceneBuilder.sceneBuilderAddBackgroundToLightSourceList(scene);
        scene.lightSourcePatchList = lights;
    }

    /**
Creates a hierarchical model of the discrete scene (the patches in the scene) using the simple
algorithm described in
- Per Christensen, "Hierarchical Techniques for Glossy Global Illumination",
  PhD Thesis, University of Washington, 1995, p 116
This hierarchy is often much more efficient for tracing rays and clustering radiosity algorithms
than the given hierarchy of bounding boxes. A pointer to the toplevel "cluster" is returned
*/
    private static RpkGeometry sceneBuilderCreateClusterHierarchy(ArrayList<Patch> patches, double epsilon) {
        PatchClusterOctreeNode rootCluster;
        RpkGeometry rootGeometry;

        // Create a toplevel cluster containing (references to) all the patches in the scene
        rootCluster = new PatchClusterOctreeNode(patches);

        // Split the toplevel cluster recursively into sub-clusters
        rootCluster.splitCluster(epsilon);
        //rootCluster->print(0);

        // Convert to a geometry hierarchy, disposing of clusters
        rootGeometry = rootCluster.convertClusterToGeometry(epsilon);

        rootCluster.destroy();
        return rootGeometry;
    }

    /**
Builds a linear list of patches making up all the geometries in the list, whether
they are primitive or not
*/
    private static void sceneBuilderPatchList(ArrayList<RpkGeometry> geometryList, ArrayList<Patch> patchList) {
        for ( int i = 0; geometryList != null && i < geometryList.size(); i++ ) {
            RpkGeometry geometry = geometryList.get(i);
            if ( geometry.isCompound() ) {
                // Recursive case
                Compound compound = (Compound)geometry;
                SceneBuilder.sceneBuilderPatchList(compound.children, patchList);
            }
            else {
                // Trivial case
                ArrayList<Patch> patchesFromNonCompounds = RpkGeometry.patchListReference(geometry);

                for ( int j = 0; patchesFromNonCompounds != null && j < patchesFromNonCompounds.size(); j++ ) {
                    Patch patch = patchesFromNonCompounds.get(j);
                    if ( patch != null ) {
                        patchList.add(patch);
                    }
                }
            }
        }
    }

    private static void sceneBuilderFillFacesBackPointers(ArrayList<RpkGeometry> geometryList) {
        if ( geometryList == null ) {
            return;
        }
        for ( int i = 0; i < geometryList.size(); i++ ) {
            RpkGeometry geometry = geometryList.get(i);
            if ( geometry == null ) {
                continue;
            }
            if ( geometry.isCompound() ) {
                Compound compound = (Compound)geometry;
                SceneBuilder.sceneBuilderFillFacesBackPointers(compound.children);
                continue;
            }
            if ( geometry.className == GeometryClassId.SURFACE_MESH ) {
                MeshSurfaceVisitor.fillFacesBackPointers((MeshSurface)geometry);
            }
        }
    }

    private static boolean sceneBuilderValidateReadableFile(
        String fileName,
        String fileRole)
    {
        File file = new File(fileName);
        if ( !file.exists() ) {
            Logger.reportMessage(null, Logger.ERROR, "SceneBuilder::sceneBuilderReadFile", String.format("Requested %s file '%s' does not exist", fileRole, fileName));
            return false;
        }
        if ( !file.isFile() ) {
            Logger.reportMessage(null, Logger.ERROR, "SceneBuilder::sceneBuilderReadFile", String.format("Requested %s file '%s' is not a regular file", fileRole, fileName));
            return false;
        }
        if ( !file.canRead() ) {
            Logger.reportMessage(null, Logger.ERROR, "SceneBuilder::sceneBuilderReadFile", String.format("Requested %s file '%s' is not readable", fileRole, fileName));
            return false;
        }

        try (FileInputStream input = new FileInputStream(fileName)) {
            int firstByte = input.read();
            if ( firstByte < 0 ) {
                Logger.reportMessage(null, Logger.ERROR, "SceneBuilder::sceneBuilderReadFile", String.format("Requested %s file '%s' is empty", fileRole, fileName));
                return false;
            }
        }
        catch ( Exception ignored ) {
            Logger.reportMessage(null, Logger.ERROR, "SceneBuilder::sceneBuilderReadFile", String.format("Requested %s file '%s' is not readable", fileRole, fileName));
            return false;
        }

        return true;
    }

    /**
Tries to read the scene in the given file. Returns false if not successful.
Returns true if successful
*/
    private static boolean sceneBuilderReadFile(
        String fileName,
        MgfReaderConfiguration mgfConfiguration,
        MgfRpkSceneBuilder mgfSceneBuilder,
        RadianceMethod radianceMethod,
        Scene scene,
        ToneMappingContext toneMapOptions,
        double epsilon)
    {
        // Check whether the file can be opened/read
        if ( !SceneBuilder.sceneBuilderValidateReadableFile(fileName, "scene") ) {
            return false;
        }

        // Prepare if errors occur when reading the new scene will abort
        scene.geometryList = null;

        Patch.setNextId(1);
        scene.background = OptionsGroupCore.createBackground();

        // Read the MGF scene through the RenderPark scene builder
        System.err.printf("Reading the scene from file '%s' ... \n", fileName);
        long last = System.nanoTime();
        MgfFileIncludeResolver files = new MgfFileIncludeResolver();
        PersistenceElement sceneFile = files.open(fileName);
        MgfReader.read(sceneFile, fileName, files, mgfConfiguration, mgfSceneBuilder);
        if ( sceneFile != null ) {
            try {
                sceneFile.close();
            }
            catch ( java.io.IOException e ) {
                Logger.reportMessage("SceneBuilder", Logger.WARNING, "sceneBuilderReadFile", "Can not close the scene file");
            }
        }
        scene.geometryList = mgfSceneBuilder.getGeometries();
        SceneBuilder.sceneBuilderFillFacesBackPointers(scene.geometryList);

        long t = System.nanoTime();
        System.err.printf( Locale.US, "Reading took %g secs.\n", (double)(t - last) / 1000000000.0);
        last = t;

        // Check for errors
        if ( scene.geometryList == null || scene.geometryList.size() == 0 ) {
            return false; // Not successful
        }

        // Build the new patch list, this is duplicating already available
        // information and as such potentially dangerous, but we need it
        // so many times
        System.err.printf("Building patch list ... ");
        System.err.flush();

        scene.patchList = new ArrayList<>();
        SceneBuilder.sceneBuilderPatchList(scene.geometryList, scene.patchList);

        t = System.nanoTime();
        System.err.printf( Locale.US, "%g secs.\n", (double)(t - last) / 1000000000.0);
        last = t;

        // Build the list of patches on light sources from the patch list
        System.err.printf("Building light source patch list ... ");
        System.err.flush();

        SceneBuilder.sceneBuilderFillLightSourcePatchList(scene);

        t = System.nanoTime();
        System.err.printf( Locale.US, "%g secs.\n", (double)(t - last) / 1000000000.0);
        last = t;

        // Build a cluster hierarchy for the new scene
        System.err.printf("Building cluster hierarchy ... ");
        System.err.flush();

        scene.clusteredRootGeometry = SceneBuilder.sceneBuilderCreateClusterHierarchy(scene.patchList, epsilon);

        // The top-level clusters, as RenderPark's ClusteredWorld: the children of
        // the root cluster, or the root itself when it is not a compound
        if ( scene.clusteredRootGeometry.className == GeometryClassId.COMPOUND ) {
            ArrayList<RpkGeometry> children = ((Compound)scene.clusteredRootGeometry).children;
            for ( int i = 0; children != null && i < children.size(); i++ ) {
                scene.clusteredGeometryList.add(children.get(i));
            }
        }
        else {
            scene.clusteredGeometryList.add(scene.clusteredRootGeometry);
            Logger.reportMessage(null, Logger.WARNING, "", "Strange clusters for this world ...");
        }

        // Dense face indices in depth-first order of the cluster hierarchy
        scene.buildFaceTable();

        t = System.nanoTime();
        System.err.printf( Locale.US, "%g secs.\n", (double)(t - last) / 1000000000.0);
        last = t;

        // Create the scene query, over the index the -scene-acceleration option chose
        scene.buildSceneQuery();

        t = System.nanoTime();
        System.err.printf( Locale.US, "Scene index (%s) creation took %g secs.\n", SceneQuery.methodName(scene.getAccelerationMethod()), (double)(t - last) / 1000000000.0);
        last = t;

        final Cie colorSpace = toneMapOptions.getColorSpace();
        // Estimate average radiance, for radiance to display RGB conversion
        System.err.printf("Computing some scene statistics ... ");
        System.err.flush();

        SceneBuilder.sceneBuilderComputeStats(scene);
        final SceneRadiometry radiometry = scene.getRadiometry();
        toneMapOptions.referenceLuminance = 5.42 * ((1.0 - colorSpace.spectrumGray(radiometry.getAverageReflectivity().getR(), radiometry.getAverageReflectivity().getG(), radiometry.getAverageReflectivity().getB())) * colorSpace.spectrumLuminance(radiometry.getEstimatedAverageRadiance().getR(), radiometry.getEstimatedAverageRadiance().getG(), radiometry.getEstimatedAverageRadiance().getB()));

        t = System.nanoTime();
        System.err.printf( Locale.US, "%g secs.\n", (double)(t - last) / 1000000000.0);
        last = t;

        // Initialize tone mapping
        System.err.printf("Initializing tone mapping ... ");
        System.err.flush();

        Adaptation.initSceneAdaptation(scene.patchList, radiometry, toneMapOptions, epsilon);

        t = System.nanoTime();
        System.err.printf( Locale.US, "%g secs.\n", (double)(t - last) / 1000000000.0);
        last = t;

        // Print statistics report
        System.out.printf(
            Locale.US,
            "\nStats: radiance.totalEmittedPower ................: %f W\n"
                + "         radiance.estimatedAverageRadiance .........: %f W / sr\n"
                + "         averageReflectivity ..............: %f\n"
                + "         radiance.maxSelfEmittedRadiance ...........: %f W / sr\n"
                + "         radiance.maxSelfEmittedPower ..............: %f W\n"
                + "         toneMapOptions.realWorldAdaptionLuminance .........: %f cd / m2\n"
                + "         totalArea ........................: %f m2\n",
            colorSpace.spectrumGray(radiometry.getTotalEmittedPower().getR(), radiometry.getTotalEmittedPower().getG(), radiometry.getTotalEmittedPower().getB()),
            colorSpace.spectrumGray(radiometry.getEstimatedAverageRadiance().getR(), radiometry.getEstimatedAverageRadiance().getG(), radiometry.getEstimatedAverageRadiance().getB()),
            colorSpace.spectrumGray(radiometry.getAverageReflectivity().getR(), radiometry.getAverageReflectivity().getG(), radiometry.getAverageReflectivity().getB()),
            colorSpace.spectrumGray(radiometry.getMaxSelfEmittedRadiance().getR(), radiometry.getMaxSelfEmittedRadiance().getG(), radiometry.getMaxSelfEmittedRadiance().getB()),
            colorSpace.spectrumGray(radiometry.getMaxSelfEmittedPower().getR(), radiometry.getMaxSelfEmittedPower().getG(), radiometry.getMaxSelfEmittedPower().getB()),
            toneMapOptions.realWorldAdaptionLuminance,
            radiometry.getTotalArea());
        //scene->print();

        // Initialize radiance for the freshly loaded scene
        System.err.printf("Initializing radiance method ... ");
        System.err.flush();

        Radiance.setRadianceMethod(radianceMethod, scene, toneMapOptions);

        t = System.nanoTime();
        System.err.printf( Locale.US, "%g secs.\n", (double)(t - last) / 1000000000.0);

        mgfSceneBuilder.removeEmptyMeshSurfaces(scene.geometryList);

        System.err.printf("Initialisations done.\n");

        return true;
    }

    public static void sceneBuilderCreateModel(
        int[] argc,
        String[] argv,
        MgfReaderConfiguration mgfConfiguration,
        MgfRpkSceneBuilder mgfSceneBuilder,
        RadianceMethod radianceMethod,
        Scene scene,
        ToneMappingContext toneMapOptions,
        double epsilon)
    {
        // All options should have disappeared from argv now
        if ( argc != null && argc.length > 0 && argc[0] > 1 ) {
            if ( argv[1] != null && argv[1].startsWith("-") ) {
                Logger.reportMessage(null, Logger.ERROR, "", String.format("Unrecognized option '%s'", argv[1]));
            }
            else if ( !SceneBuilder.sceneBuilderReadFile(argv[1], mgfConfiguration, mgfSceneBuilder, radianceMethod, scene, toneMapOptions, epsilon) ) {
                System.exit(1);
            }
        }
    }
}
