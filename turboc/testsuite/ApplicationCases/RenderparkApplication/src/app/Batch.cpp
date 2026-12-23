#include <string.h>
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include <stdio.h>
#include "vsdk/toolkit/options/RpkConfiguration.h"
#include "vsdk/toolkit/render/ImageOutputTarget.h"
#include "vsdk/toolkit/io/wrapper/FileUncompressWrapper.h"
#include "vsdk/toolkit/render/Canvas.h"
#include "vsdk/toolkit/scene/builder/RadianceImageExporter.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "java/io/ByteArrayOutputStream.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "app/Batch.h"

#ifdef OPEN_GL_ENABLED
    #include "vsdk/toolkit/render/opengl/RenderOpenGL.h"
#endif

#ifdef RAYTRACING_ENABLED
    #include "app/Raytrace.h"
#endif

const RayTracer *Batch::currentRayTracer = NULL;

#ifdef RAYTRACING_ENABLED
void
Batch::batchRayTraceSaveImage(
    const char *fileName,
    OutputStream *outputStream,
    const int isPipe,
    const Scene *scene,
    const RadianceMethod * /*radianceMethod*/,
    const RayTracer *rayTracer,
    ToneMappingContext * /*toneMapOptions*/,
    const RpkConfiguration * /*renderOptions*/)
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
        OutputStream *outputStream,
        int isPipe,
        const Scene *scene,
        const RadianceMethod *radianceMethod,
        const RayTracer *rayTracer,
        ToneMappingContext *toneMapOptions,
        const RpkConfiguration *renderOptions),
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const RayTracer *rayTracer,
    ToneMappingContext *toneMapOptions,
    const RpkConfiguration *renderOptions)
{
    int isPipe;
    OutputStream *outputStream = FileUncompressWrapper::openOutputStreamCompressWrapper(fileName, &isPipe);

    // Call the user supplied procedure to process the file
    processFileCallback(fileName, outputStream, isPipe, scene, radianceMethod, rayTracer, toneMapOptions, renderOptions);

    FileUncompressWrapper::closeOutputStream(outputStream);
}

void
Batch::batchSaveRadianceImage(
    const char *fileName,
    OutputStream *outputStream,
    const int isPipe,
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const RayTracer * /*rayTracer*/,
    ToneMappingContext *toneMapOptions,
    const RpkConfiguration *renderOptions)
{
    long long t;
    const char *extension;

    if ( outputStream == NULL ) {
        return;
    }

    Canvas::canvasPushMode();

    extension = ImageOutputTarget::imageFileExtension(fileName);
    if ( strncasecmp(extension, "logluv", 6) == 0 ) {
        System::out.printf("Saving LOGLUV image to file '%s' ....... ", fileName);
    } else {
        System::out.printf("Saving RGB image to file '%s' .......... ", fileName);
    }
    System::out.flush();

    t = System::nanoTime();

    RadianceImageExporter::exportImage(fileName, outputStream, isPipe, scene, radianceMethod, toneMapOptions, renderOptions->isSmoothShading(), renderOptions->isBackfaceCulling(), VSDK::EPSILON);

    System::out.printf(
        "%g secs.\n",
        ((double)(((double)(System::nanoTime() - t)) / 1000000000.0)));
    Canvas::canvasPullMode();
}

/**
Adds the leaf elements of a Galerkin element hierarchy to the model, in the
order of a depth-first walk (irregular, then regular sub-elements): each leaf is one face, with the
radiance at its vertices mapped to display colors
*/
void
Batch::addGalerkinLeafFaces(const GalerkinElement *element, const ToneMappingContext &toneMapOptions, RadianceModelWrl *model) {
    const ArrayList<GalerkinElement *> *irregularSubElements = element->getIrregularSubElements();
    GalerkinElement **regularSubElements = element->getRegularSubElements();

    for ( int i = 0; irregularSubElements != NULL && i < irregularSubElements->size(); i++ ) {
        addGalerkinLeafFaces(irregularSubElements->get(i), toneMapOptions, model);
    }

    if ( regularSubElements != NULL ) {
        for ( int i = 0; i < 4; i++ ) {
            addGalerkinLeafFaces(regularSubElements[i], toneMapOptions, model);
        }
    }

    if ( irregularSubElements == NULL && regularSubElements == NULL ) {
        const GalerkinElement *leaf = element;
        Vector3Dd points[8];
        ColorRgb radiances[4];
        ColorRgb colors[4];
        const int numberOfVertices = leaf->vertices(points);
        leaf->vertexRadiances(radiances);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            colors[i] = ToneMap::radianceToRgb(radiances[i], toneMapOptions);
        }
        model->addFace(numberOfVertices, points, colors);
    }
}

/**
Saves the model of the radiance method as VRML: only the Galerkin method has
one, its element hierarchy, which is turned here into a VRML 97 document
that VITRAL's WriterWrl writes
*/
void
Batch::batchSaveRadianceModel(
    const char *fileName,
    OutputStream *outputStream,
    const int /*isPipe*/,
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const RayTracer */*rayTracer*/,
    ToneMappingContext *toneMapOptions,
    const RpkConfiguration *renderOptions)
{
    long long t;

    if ( outputStream == NULL ) {
        return;
    }

    Canvas::canvasPushMode();
    System::out.printf("Saving VRML model to file '%s' ... ", fileName);
    System::out.flush();
    t = System::nanoTime();

    if ( radianceMethod != NULL
         && radianceMethod->className == GALERKIN
         && ((const GalerkinRadianceMethod *)radianceMethod)->getSolver().getTopCluster() != NULL ) {
        if ( !renderOptions->isSmoothShading() ) {
            Logger::reportMessage("Batch", Logger::WARNING, "", "I assume you want a smooth shaded model ...");
        }
        RadianceModelWrl model;
        addGalerkinLeafFaces(
            ((const GalerkinRadianceMethod *)radianceMethod)->getSolver().getTopCluster(), *toneMapOptions, &model);
        const WrlDocument *document = model.toDocument(*scene->camera, renderOptions->isBackfaceCulling(), VSDK::EPSILON);
        // The element closes its stream: the caller's stream gets the bytes
        ByteArrayOutputStream text;
        FilePersistenceElement *target = new FilePersistenceElement(&text);
        const BOOLEAN written = WriterWrl::writeDocument(*document, target, MODEL_SIGNIFICANT_DIGITS);
        delete target;
        delete document;
        if ( written ) {
            FilePersistenceElement::writeBytes(*outputStream, text.toByteArray(), (int)text.size());
        } else {
            Logger::reportMessage("Batch", Logger::ERROR, "batchSaveRadianceModel", "The VRML model can not be written");
        }
    }

    System::out.printf(
        "%g secs.\n",
        ((double)(((double)(System::nanoTime() - t)) / 1000000000.0)));
    Canvas::canvasPullMode();
}

void
Batch::batchExecuteRadianceSimulation(
    Scene *scene,
    RadianceMethod *radianceMethod,
    const RayTracer *rayTracer,
    ToneMappingContext *toneMapOptions,
    RpkConfiguration *renderOptions,
    const BatchOutputOptions &batchOptions,
    double epsilon)
{
    long long startTime;
    long long wasted_start;
    double wastedSecs;

    if ( scene->geometryList == NULL || scene->geometryList->size() == 0 ) {
        System::out.printf("Empty world? Missing argument to some command line parameter option?\n");
        return;
    }

    Batch::currentRayTracer = rayTracer;

    startTime = System::nanoTime();
    wastedSecs = 0.0;

    if ( radianceMethod != NULL ) {
        System::out.printf("Doing %s ...\n", radianceMethod->getRadianceMethodName());

        System::out.flush();
        System::err.flush();

        // The importance computations render patch IDs during the first step
        Scene::fitCameraClippingPlanes(scene->camera, scene->geometryList, epsilon);

        bool done = false;
        for ( int iterationNumber = 0;
              iterationNumber < batchOptions.getIterations() && !done;
              iterationNumber++ ) {
            System::out.printf("-----------------------------------\n"
               "radiance iteration %04d\n"
               "-----------------------------------\n\n", iterationNumber);

            Canvas::canvasPushMode();
            done = radianceMethod->doStep(scene, renderOptions->isBackfaceCulling(), epsilon);
            Canvas::canvasPullMode();

            System::out.flush();
            System::err.flush();

            System::out.printf("%s", radianceMethod->getStats());

            Scene::fitCameraClippingPlanes(scene->camera, scene->geometryList, epsilon);

            System::out.flush();
            System::err.flush();

            wasted_start = System::nanoTime();

            // With -save-last-only, the image and the model are saved only
            // after the last iteration (the last one asked for, or the one
            // after which the method is done)
            const bool lastIteration = done || iterationNumber == batchOptions.getIterations() - 1;
            const bool saveImage = batchOptions.isSaveLastOnly() ? lastIteration : !(iterationNumber % batchOptions.getSaveEvery());
            const bool saveModel = !batchOptions.isSaveLastOnly() || lastIteration;

            if ( saveImage && *batchOptions.getRadianceImageOutput() ) {
                int n = ((int)(strlen(batchOptions.getRadianceImageOutput()))) + 1;
                char *fileName = new char[n];
                snprintf(
                    fileName,
                    n,
                    batchOptions.getRadianceImageOutput(),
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

            if ( saveModel && *batchOptions.getRadianceModelOutput() ) {
                int n = ((int)(strlen(batchOptions.getRadianceModelOutput()))) + 1;
                char *fileName = new char[n];
                snprintf(
                    fileName,
                    n,
                    batchOptions.getRadianceModelOutput(),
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

            wastedSecs += ((double)(
                ((double)(wasted_start - System::nanoTime())) / 1000000000.0));

            System::out.flush();
            System::err.flush();
        }
    } else {
        System::out.printf("(No world-space radiance computations are being done)\n");
    }

    if ( batchOptions.isTimingsEnabled() ) {
        System::out.printf("Radiance total time %g secs.\n",
                ((double)(((double)(System::nanoTime() - startTime)) / 1000000000.0)) - wastedSecs);
    }

    #ifdef RAYTRACING_ENABLED
        if ( Batch::currentRayTracer != NULL ) {
            System::out.printf("Doing %s ...\n", Batch::currentRayTracer->getName());

            startTime = System::nanoTime();
            Raytrace::rayTraceExecute(
                NULL,
                NULL,
                false,
                scene,
                radianceMethod,
                Batch::currentRayTracer,
                toneMapOptions,
                renderOptions,
                epsilon);

            if ( batchOptions.isTimingsEnabled() ) {
                System::out.printf("Raytracing total time %g secs.\n",
                        ((double)(((double)(System::nanoTime() - startTime)) / 1000000000.0)));
            }

            Batch::batchProcessFile(
                batchOptions.getRaytracingImageOutput(),
                Batch::batchRayTraceSaveImage,
                scene,
                radianceMethod,
                Batch::currentRayTracer,
                toneMapOptions,
                renderOptions);
        } else {
            System::out.printf("(No pixel-based radiance computations are being done)\n");
        }
    #endif

    System::out.printf("Computations finished.\n");
    Batch::currentRayTracer = NULL;
}
