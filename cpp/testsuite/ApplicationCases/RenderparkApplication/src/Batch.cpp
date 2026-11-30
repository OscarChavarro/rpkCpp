#include <cstring>
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "java/util/Formatter.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/ImageOutputTarget.h"
#include "vsdk/toolkit/io/wrapper/FileUncompressWrapper.h"
#include "vsdk/toolkit/render/Canvas.h"
#include "vsdk/toolkit/render/RadianceImageExporter.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/io/wrl/VrmlWriter.h"
#include "vsdk/toolkit/tonemap/ToneMap.h"
#include "Batch.h"
#include "options/OptionsGroupBatch.h"

#ifdef OPEN_GL_ENABLED
    #include "vsdk/toolkit/render/opengl/RenderOpenGL.h"
#endif

#ifdef RAYTRACING_ENABLED
    #include "Raytrace.h"
#endif

BatchOptions Batch::batchOptions;
const RayTracer *Batch::currentRayTracer = nullptr;

const BatchOptions *
Batch::batchGetOptions() {
    return &batchOptions;
}

void
Batch::generalParseOptions(int *argc, char **argv) {
    OptionsGroupBatch::parse(argc, argv, batchOptions);
}

#ifdef RAYTRACING_ENABLED
void
Batch::batchRayTraceSaveImage(
    const char *fileName,
    java::OutputStream *outputStream,
    const int isPipe,
    const Scene *scene,
    const RadianceMethod * /*radianceMethod*/,
    const RayTracer *rayTracer,
    ToneMappingContext * /*toneMapOptions*/,
    const RendererConfiguration * /*renderOptions*/)
{
    Raytrace::rayTraceSaveImage(
        fileName,
        outputStream,
        isPipe,
        scene,
        rayTracer);
}
#endif

/**
This routine was copied from uit.c, leaving out all interface related things
*/
void
Batch::batchProcessFile(
    const char *fileName,
    void (*processFileCallback)(
        const char *fileName,
        java::OutputStream *outputStream,
        int isPipe,
        const Scene *scene,
        const RadianceMethod *radianceMethod,
        const RayTracer *rayTracer,
        ToneMappingContext *toneMapOptions,
        const RendererConfiguration *renderOptions),
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const RayTracer *rayTracer,
    ToneMappingContext *toneMapOptions,
    const RendererConfiguration *renderOptions)
{
    int isPipe;
    java::OutputStream * const outputStream = FileUncompressWrapper::openOutputStreamCompressWrapper(fileName, &isPipe);

    // Call the user supplied procedure to process the file
    processFileCallback(fileName, outputStream, isPipe, scene, radianceMethod, rayTracer, toneMapOptions, renderOptions);

    FileUncompressWrapper::closeOutputStream(outputStream);
}

void
Batch::batchSaveRadianceImage(
    const char *fileName,
    java::OutputStream *outputStream,
    const int isPipe,
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const RayTracer * /*rayTracer*/,
    ToneMappingContext *toneMapOptions,
    const RendererConfiguration *renderOptions)
{
    long long t;
    const char *extension;

    if ( outputStream == nullptr ) {
        return;
    }

    Canvas::canvasPushMode();

    extension = ImageOutputTarget::imageFileExtension(fileName);
    if ( strncasecmp(extension, "logluv", 6) == 0 ) {
        java::System::out.printf("Saving LOGLUV image to file '%s' ....... ", fileName);
    } else {
        java::System::out.printf("Saving RGB image to file '%s' .......... ", fileName);
    }
    java::System::out.flush();

    t = java::System::nanoTime();

    RadianceImageExporter::exportImage(fileName, outputStream, isPipe, scene, radianceMethod, toneMapOptions, renderOptions, VSDK::EPSILON);

    java::System::out.printf(
        "%g secs.\n",
        static_cast<double>(static_cast<double>(java::System::nanoTime() - t) / 1000000000.0));
    Canvas::canvasPullMode();
}

/**
Adds the leaf elements of a Galerkin element hierarchy to the face set, in the
order of Element::traverseAllLeafElements: each leaf is one face, with the
radiance at its vertices mapped to display colors
*/
void
Batch::addGalerkinLeafFaces(Element *element, const ToneMappingContext &toneMapOptions, VrmlFaceSet *faceSet) {
    const java::ArrayList<Element *> *irregularSubElements = element->getIrregularSubElements();
    Element **regularSubElements = element->getRegularSubElements();

    for ( int i = 0; irregularSubElements != nullptr && i < irregularSubElements->size(); i++ ) {
        addGalerkinLeafFaces(irregularSubElements->get(i), toneMapOptions, faceSet);
    }

    if ( regularSubElements != nullptr ) {
        for ( int i = 0; i < 4; i++ ) {
            addGalerkinLeafFaces(regularSubElements[i], toneMapOptions, faceSet);
        }
    }

    if ( irregularSubElements == nullptr && regularSubElements == nullptr ) {
        const GalerkinElement *leaf = static_cast<const GalerkinElement *>(element);
        Vector3Dd points[8];
        ColorRgb radiances[4];
        ColorRgb colors[4];
        const int numberOfVertices = leaf->vertices(points);
        leaf->vertexRadiances(radiances);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            colors[i] = ToneMap::radianceToRgb(radiances[i], toneMapOptions);
        }
        faceSet->addFace(numberOfVertices, points, colors);
    }
}

/**
Saves the model of the radiance method as VRML: only the Galerkin method has
one, its element hierarchy, which is turned here into the writer's face set
*/
void
Batch::batchSaveRadianceModel(
    const char *fileName,
    java::OutputStream *outputStream,
    const int /*isPipe*/,
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const RayTracer */*rayTracer*/,
    ToneMappingContext *toneMapOptions,
    const RendererConfiguration *renderOptions)
{
    long long t;

    if ( outputStream == nullptr ) {
        return;
    }

    Canvas::canvasPushMode();
    java::System::out.printf("Saving VRML model to file '%s' ... ", fileName);
    java::System::out.flush();
    t = java::System::nanoTime();

    if ( radianceMethod != nullptr
         && radianceMethod->className == GALERKIN
         && GalerkinRadianceMethod::galerkinState.topCluster != nullptr ) {
        VrmlFaceSet faceSet;
        addGalerkinLeafFaces(GalerkinRadianceMethod::galerkinState.topCluster, *toneMapOptions, &faceSet);
        VrmlWriter::write(scene->camera, outputStream, renderOptions, faceSet, VSDK::EPSILON);
    }

    java::System::out.printf(
        "%g secs.\n",
        static_cast<double>(static_cast<double>(java::System::nanoTime() - t) / 1000000000.0));
    Canvas::canvasPullMode();
}

/**
Fits the camera's near and far clipping distances to the scene geometry, the
same way with or without an OpenGL display
*/
void
Batch::fitCameraClippingPlanes(Scene *scene, double epsilon) {
    if ( scene->geometryList == nullptr || scene->geometryList->size() == 0 ) {
        scene->camera->far = 10.0;
        scene->camera->near = 0.1;
        return;
    }
    AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox::empty();
    RpkGeometry::listBounds(scene->geometryList, &bounds);
    scene->camera->fitClippingPlanes(bounds, epsilon);
}

void
Batch::batchExecuteRadianceSimulation(
    Scene *scene,
    RadianceMethod *radianceMethod,
    const RayTracer *rayTracer,
    ToneMappingContext *toneMapOptions,
    RendererConfiguration *renderOptions,
    double epsilon)
{
    long long startTime;
    long long wasted_start;
    double wastedSecs;

    if ( scene->geometryList == nullptr || scene->geometryList->size() == 0 ) {
        java::System::out.printf("Empty world? Missing argument to some command line parameter option?\n");
        return;
    }

    Batch::currentRayTracer = rayTracer;

    startTime = java::System::nanoTime();
    wastedSecs = 0.0;

    if ( radianceMethod != nullptr ) {
        java::System::out.printf("Doing %s ...\n", radianceMethod->getRadianceMethodName());

        java::System::out.flush();
        java::System::err.flush();

        // The importance computations render patch IDs during the first step
        Batch::fitCameraClippingPlanes(scene, epsilon);

        bool done = false;
        for ( int iterationNumber = 0;
              iterationNumber < batchOptions.iterations && !done;
              iterationNumber++ ) {
            java::System::out.printf("-----------------------------------\n"
               "radiance iteration %04d\n"
               "-----------------------------------\n\n", iterationNumber);

            Canvas::canvasPushMode();
            done = radianceMethod->doStep(scene, renderOptions, epsilon);
            Canvas::canvasPullMode();

            java::System::out.flush();
            java::System::err.flush();

            java::System::out.printf("%s", radianceMethod->getStats());

            Batch::fitCameraClippingPlanes(scene, epsilon);

            java::System::out.flush();
            java::System::err.flush();

            wasted_start = java::System::nanoTime();

            // With -save-last-only, the image and the model are saved only
            // after the last iteration (the last one asked for, or the one
            // after which the method is done)
            const bool lastIteration = done || iterationNumber == batchOptions.iterations - 1;
            const bool saveImage = batchOptions.saveLastOnly ? lastIteration : !(iterationNumber % batchOptions.saveModulo);
            const bool saveModel = !batchOptions.saveLastOnly || lastIteration;

            if ( saveImage && *batchOptions.radianceImageFileNameFormat ) {
                const int n = static_cast<int>(strlen(batchOptions.radianceImageFileNameFormat)) + 1;
                char * const fileName = new char[n];
                java::Formatter::format(
                    fileName,
                    n,
                    batchOptions.radianceImageFileNameFormat,
                    iterationNumber);
                Batch::batchProcessFile(
                    fileName,
                    Batch::batchSaveRadianceImage,
                    scene,
                    radianceMethod,
                    rayTracer,
                    toneMapOptions,
                    renderOptions);
                delete[] fileName;
            }

            if ( saveModel && *batchOptions.radianceModelFileNameFormat ) {
                const int n = static_cast<int>(strlen(batchOptions.radianceModelFileNameFormat)) + 1;
                char * const fileName = new char[n];
                java::Formatter::format(
                    fileName,
                    n,
                    batchOptions.radianceModelFileNameFormat,
                    iterationNumber);
                Batch::batchProcessFile(
                    fileName,
                    Batch::batchSaveRadianceModel,
                    scene,
                    radianceMethod,
                    rayTracer,
                    toneMapOptions,
                    renderOptions);
                delete[] fileName;
            }

            wastedSecs += static_cast<double>(
                static_cast<double>(wasted_start - java::System::nanoTime()) / 1000000000.0);

            java::System::out.flush();
            java::System::err.flush();
        }
    } else {
        java::System::out.printf("(No world-space radiance computations are being done)\n");
    }

    if ( batchOptions.timings ) {
        java::System::out.printf("Radiance total time %g secs.\n",
                static_cast<double>(static_cast<double>(java::System::nanoTime() - startTime) / 1000000000.0) - wastedSecs);
    }

    #ifdef RAYTRACING_ENABLED
        if ( Batch::currentRayTracer != nullptr ) {
            java::System::out.printf("Doing %s ...\n", Batch::currentRayTracer->getName());

            startTime = java::System::nanoTime();
            Raytrace::rayTraceExecute(
                nullptr,
                nullptr,
                false,
                scene,
                radianceMethod,
                Batch::currentRayTracer,
                toneMapOptions,
                renderOptions,
                epsilon);

            if ( batchOptions.timings ) {
                java::System::out.printf("Raytracing total time %g secs.\n",
                        static_cast<double>(static_cast<double>(java::System::nanoTime() - startTime) / 1000000000.0));
            }

            Batch::batchProcessFile(
                batchOptions.raytracingImageFileName,
                Batch::batchRayTraceSaveImage,
                scene,
                radianceMethod,
                Batch::currentRayTracer,
                toneMapOptions,
                renderOptions);
        } else {
            java::System::out.printf("(No pixel-based radiance computations are being done)\n");
        }
    #endif

    java::System::out.printf("Computations finished.\n");
    Batch::currentRayTracer = nullptr;
}
