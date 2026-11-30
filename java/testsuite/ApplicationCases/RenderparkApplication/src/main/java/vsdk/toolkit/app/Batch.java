package vsdk.toolkit.app;

import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Locale;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.elements.Element;
import vsdk.toolkit.galerkin.GalerkinElement;
import vsdk.toolkit.io.wrl.VrmlFaceSet;
import vsdk.toolkit.io.wrl.VrmlWriter;
import vsdk.toolkit.scene.RadianceMethodAlgorithm;
import vsdk.toolkit.tonemap.ToneMap;
import vsdk.toolkit.app.options.BatchOptions;
import vsdk.toolkit.app.options.OptionsGroupBatch;
import vsdk.toolkit.material.RendererConfiguration;
import vsdk.toolkit.render.ImageOutputTarget;
import vsdk.toolkit.io.wrapper.FileUncompressWrapper;
import vsdk.toolkit.raycasting.common.RayTracer;
import vsdk.toolkit.render.Canvas;
import vsdk.toolkit.render.RadianceImageExporter;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.galerkin.GalerkinRadianceMethod;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.tonemap.ToneMappingContext;

public final class Batch {
    @FunctionalInterface
    private interface ProcessFileCallback {
        void apply(
            String fileName,
            OutputStream outputStream,
            int isPipe,
            Scene scene,
            RadianceMethod radianceMethod,
            RayTracer rayTracer,
            ToneMappingContext toneMapOptions,
            RendererConfiguration renderOptions);
    }

    private static final BatchOptions batchOptions = new BatchOptions();
    private static RayTracer currentRayTracer = null;

    private Batch() {
    }

    public static BatchOptions batchGetOptions() {
        return batchOptions;
    }

    public static void generalParseOptions(int[] argc, String[] argv) {
        OptionsGroupBatch.parse(argc, argv, batchOptions);
    }

    private static void batchRayTraceSaveImage(
        String fileName,
        OutputStream outputStream,
        int isPipe,
        Scene scene,
        RadianceMethod radianceMethod,
        RayTracer rayTracer,
        ToneMappingContext toneMapOptions,
        RendererConfiguration renderOptions)
    {
        if ( radianceMethod != null || toneMapOptions != null || renderOptions != null ) {
            // Parameters intentionally unused in C++ implementation.
        }
        Raytrace.rayTraceSaveImage(fileName, outputStream, isPipe, scene, rayTracer);
    }

    /**
This routine was copied from uit.c, leaving out all interface related things
*/
    private static void batchProcessFile(
        String fileName,
        ProcessFileCallback processFileCallback,
        Scene scene,
        RadianceMethod radianceMethod,
        RayTracer rayTracer,
        ToneMappingContext toneMapOptions,
        RendererConfiguration renderOptions)
    {
        int[] isPipe = new int[] {0};
        OutputStream outputStream = FileUncompressWrapper.openOutputStreamCompressWrapper(fileName, isPipe);

        // Call the user supplied procedure to process the file
        processFileCallback.apply(
            fileName,
            outputStream,
            isPipe[0],
            scene,
            radianceMethod,
            rayTracer,
            toneMapOptions,
            renderOptions);

        FileUncompressWrapper.closeOutputStream(outputStream);
    }

    private static void batchSaveRadianceImage(
        String fileName,
        OutputStream outputStream,
        int isPipe,
        Scene scene,
        RadianceMethod radianceMethod,
        RayTracer rayTracer,
        ToneMappingContext toneMapOptions,
        RendererConfiguration renderOptions)
    {
        if ( rayTracer != null ) {
            // Parameter intentionally unused in C++ implementation.
        }

        if ( outputStream == null ) {
            return;
        }

        Canvas.canvasPushMode();

        String extension = ImageOutputTarget.imageFileExtension(fileName);
        if ( extension != null && extension.regionMatches(true, 0, "logluv", 0, 6) ) {
            System.out.printf("Saving LOGLUV image to file '%s' ....... ", fileName);
        }
        else {
            System.out.printf("Saving RGB image to file '%s' .......... ", fileName);
        }
        System.out.flush();

        long t = System.nanoTime();

        RadianceImageExporter.exportImage(
            fileName,
            outputStream,
            isPipe,
            scene,
            radianceMethod,
            toneMapOptions,
            renderOptions,
            VSDK.EPSILON);

        System.out.printf(Locale.US, "%g secs.\n", (double)(System.nanoTime() - t) / 1000000000.0);
        Canvas.canvasPullMode();
    }

    /**
    Adds the leaf elements of a Galerkin element hierarchy to the face set, each
    one with the tone mapped radiance at its vertices
    */
    private static void addGalerkinLeafFaces(Element element, ToneMappingContext toneMapOptions, VrmlFaceSet faceSet) {
        final ArrayList<Element> irregularSubElements = element.getIrregularSubElements();
        final Element[] regularSubElements = element.getRegularSubElements();

        for ( int i = 0; irregularSubElements != null && i < irregularSubElements.size(); i++ ) {
            addGalerkinLeafFaces(irregularSubElements.get(i), toneMapOptions, faceSet);
        }

        if ( regularSubElements != null ) {
            for ( int i = 0; i < 4; i++ ) {
                addGalerkinLeafFaces(regularSubElements[i], toneMapOptions, faceSet);
            }
        }

        if ( irregularSubElements == null && regularSubElements == null ) {
            final GalerkinElement leaf = (GalerkinElement)element;
            Vector3Dd[] points = new Vector3Dd[8];
            ColorRgb[] radiances = new ColorRgb[4];
            ColorRgb[] colors = new ColorRgb[4];
            final int numberOfVertices = leaf.vertices(points);
            leaf.vertexRadiances(radiances);
            for ( int i = 0; i < numberOfVertices; i++ ) {
                colors[i] = ToneMap.radianceToRgb(radiances[i], toneMapOptions);
            }
            faceSet.addFace(numberOfVertices, points, colors);
        }
    }

    /**
    Saves the model of the radiance method as VRML: only the Galerkin method has
    one, its element hierarchy, which is turned here into the writer's face set
    */
    private static void batchSaveRadianceModel(
        String fileName,
        OutputStream outputStream,
        int isPipe,
        Scene scene,
        RadianceMethod radianceMethod,
        RayTracer rayTracer,
        ToneMappingContext toneMapOptions,
        RendererConfiguration renderOptions)
    {
        if ( isPipe != 0 || rayTracer != null ) {
            // Parameters intentionally unused in C++ implementation.
        }

        if ( outputStream == null ) {
            return;
        }

        Canvas.canvasPushMode();
        System.out.printf("Saving VRML model to file '%s' ... ", fileName);
        System.out.flush();
        long t = System.nanoTime();

        if ( radianceMethod != null
             && radianceMethod.className == RadianceMethodAlgorithm.GALERKIN
             && GalerkinRadianceMethod.galerkinState.topCluster != null ) {
            VrmlFaceSet faceSet = new VrmlFaceSet();
            addGalerkinLeafFaces(GalerkinRadianceMethod.galerkinState.topCluster, toneMapOptions, faceSet);
            VrmlWriter.write(scene.camera, outputStream, renderOptions, faceSet, VSDK.EPSILON);
        }

        System.out.printf(Locale.US, "%g secs.\n", (double)(System.nanoTime() - t) / 1000000000.0);
        Canvas.canvasPullMode();
    }

    private static String formatFileName(String format, int iterationNumber) {
        if ( format == null || format.isEmpty() ) {
            return "";
        }
        try {
            return String.format(Locale.US, format, iterationNumber);
        }
        catch ( Exception ignored ) {
            return format;
        }
    }

    /**
    Fits the camera's near and far clipping distances to the scene geometry, the
    same way with or without an OpenGL display
    */
    private static void fitCameraClippingPlanes(Scene scene, double epsilon) {
        if ( scene.geometryList == null || scene.geometryList.size() == 0 ) {
            scene.camera.far = 10.0;
            scene.camera.near = 0.1;
            return;
        }
        final AxisAlignedBoundingBox bounds = RpkGeometry.listBounds(scene.geometryList, AxisAlignedBoundingBox.empty());
        scene.camera.fitClippingPlanes(bounds, epsilon);
    }

    public static void batchExecuteRadianceSimulation(
        Scene scene,
        RadianceMethod radianceMethod,
        RayTracer rayTracer,
        ToneMappingContext toneMapOptions,
        RendererConfiguration renderOptions,
        double epsilon)
    {
        if ( scene == null || scene.geometryList == null || scene.geometryList.size() == 0 ) {
            System.out.printf("Empty world? Missing argument to some command line parameter option?\n");
            return;
        }

        Batch.currentRayTracer = rayTracer;

        long startTime = System.nanoTime();
        double wastedSecs = 0.0;

        if ( radianceMethod != null ) {
            System.out.printf("Doing %s ...\n", radianceMethod.getRadianceMethodName());

            System.out.flush();
            System.err.flush();

            // The importance computations render patch IDs during the first step
            Batch.fitCameraClippingPlanes(scene, epsilon);

            boolean done = false;
            for ( int iterationNumber = 0;
                  iterationNumber < batchOptions.iterations && !done;
                  iterationNumber++ ) {
                System.out.printf(
                    "-----------------------------------\n"
                    + "radiance iteration %04d\n"
                    + "-----------------------------------\n\n",
                    iterationNumber);

                Canvas.canvasPushMode();
                done = radianceMethod.doStep(scene, renderOptions, epsilon);
                Canvas.canvasPullMode();

                System.out.flush();
                System.err.flush();

                System.out.printf("%s", radianceMethod.getStats());

                Batch.fitCameraClippingPlanes(scene, epsilon);

                System.out.flush();
                System.err.flush();

                long wastedStart = System.nanoTime();

                // With -save-last-only, the image and the model are saved only
                // after the last iteration (the last one asked for, or the one
                // after which the method is done)
                final boolean lastIteration = done || iterationNumber == batchOptions.iterations - 1;
                final boolean saveImage = batchOptions.saveLastOnly != 0
                    ? lastIteration
                    : batchOptions.saveModulo != 0 && (iterationNumber % batchOptions.saveModulo) == 0;
                final boolean saveModel = batchOptions.saveLastOnly == 0 || lastIteration;

                if ( saveImage
                     && batchOptions.radianceImageFileNameFormat != null
                     && !batchOptions.radianceImageFileNameFormat.isEmpty() ) {
                    String fileName = formatFileName(batchOptions.radianceImageFileNameFormat, iterationNumber);
                    Batch.batchProcessFile(
                        fileName,
                        Batch::batchSaveRadianceImage,
                        scene,
                        radianceMethod,
                        rayTracer,
                        toneMapOptions,
                        renderOptions);
                }

                if ( saveModel
                     && batchOptions.radianceModelFileNameFormat != null
                     && !batchOptions.radianceModelFileNameFormat.isEmpty() ) {
                    String fileName = formatFileName(batchOptions.radianceModelFileNameFormat, iterationNumber);
                    Batch.batchProcessFile(
                        fileName,
                        Batch::batchSaveRadianceModel,
                        scene,
                        radianceMethod,
                        rayTracer,
                        toneMapOptions,
                        renderOptions);
                }

                wastedSecs += (double)((double)(wastedStart - System.nanoTime()) / 1000000000.0);

                System.out.flush();
                System.err.flush();
            }
        }
        else {
            System.out.printf("(No world-space radiance computations are being done)\n");
        }

        if ( batchOptions.timings != 0 ) {
            System.out.printf(
                Locale.US,
                "Radiance total time %g secs.\n",
                (double)(System.nanoTime() - startTime) / 1000000000.0 - wastedSecs);
        }

        if ( Batch.currentRayTracer != null ) {
            System.out.printf("Doing %s ...\n", Batch.currentRayTracer.getName());

            startTime = System.nanoTime();
            Raytrace.rayTraceExecute(
                null,
                null,
                0,
                scene,
                radianceMethod,
                Batch.currentRayTracer,
                toneMapOptions,
                renderOptions,
                epsilon);

            if ( batchOptions.timings != 0 ) {
                System.out.printf(
                    Locale.US,
                    "Raytracing total time %g secs.\n",
                    (double)(System.nanoTime() - startTime) / 1000000000.0);
            }

            Batch.batchProcessFile(
                batchOptions.raytracingImageFileName,
                Batch::batchRayTraceSaveImage,
                scene,
                radianceMethod,
                Batch.currentRayTracer,
                toneMapOptions,
                renderOptions);
        }
        else {
            System.out.printf("(No pixel-based radiance computations are being done)\n");
        }

        System.out.printf("Computations finished.\n");
        Batch.currentRayTracer = null;
    }
}
