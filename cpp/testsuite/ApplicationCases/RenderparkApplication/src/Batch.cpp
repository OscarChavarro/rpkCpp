#include <cstdio>
#include <cstring>
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/options/RpkConfiguration.h"
#include "vsdk/toolkit/render/ImageOutputTarget.h"
#include "vsdk/toolkit/io/wrapper/FileUncompressWrapper.h"
#include "vsdk/toolkit/scene/builder/RadianceImageExporter.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "java/io/ByteArrayOutputStream.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "Batch.h"

#ifdef OPEN_GL_ENABLED
    #include "vsdk/toolkit/render/opengl/RenderOpenGL.h"
#endif

#ifdef RAYTRACING_ENABLED
    #include "Raytrace.h"
#endif

const RayTracer *Batch::currentRayTracer = nullptr;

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
        java::OutputStream *outputStream,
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
    const RpkConfiguration *renderOptions)
{
    long long t;
    const char *extension;

    if ( outputStream == nullptr ) {
        return;
    }

    extension = ImageOutputTarget::imageFileExtension(fileName);
    if ( strncasecmp(extension, "logluv", 6) == 0 ) {
        java::System::out.printf("Saving LOGLUV image to file '%s' ....... ", fileName);
    } else {
        java::System::out.printf("Saving RGB image to file '%s' .......... ", fileName);
    }
    java::System::out.flush();

    t = java::System::nanoTime();

    RadianceImageExporter::exportImage(fileName, outputStream, isPipe, scene, radianceMethod, toneMapOptions, renderOptions->isSmoothShading(), renderOptions->isBackfaceCulling(), VSDK::EPSILON);

    java::System::out.printf(
        "%g secs.\n",
        static_cast<double>(static_cast<double>(java::System::nanoTime() - t) / 1000000000.0));
}

/**
Adds the leaf elements of a Galerkin element hierarchy to the model, in the
order of a depth-first walk (irregular, then regular sub-elements): each leaf is one face, with the
radiance at its vertices mapped to display colors
*/
void
Batch::addGalerkinLeafFaces(const GalerkinElement *element, const ToneMappingContext &toneMapOptions, RadianceModelWrl *model) {
    const java::ArrayList<GalerkinElement *> *irregularSubElements = element->getIrregularSubElements();
    GalerkinElement **regularSubElements = element->getRegularSubElements();

    for ( int i = 0; irregularSubElements != nullptr && i < irregularSubElements->size(); i++ ) {
        addGalerkinLeafFaces(irregularSubElements->get(i), toneMapOptions, model);
    }

    if ( regularSubElements != nullptr ) {
        for ( int i = 0; i < 4; i++ ) {
            addGalerkinLeafFaces(regularSubElements[i], toneMapOptions, model);
        }
    }

    if ( irregularSubElements == nullptr && regularSubElements == nullptr ) {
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
    java::OutputStream *outputStream,
    const int /*isPipe*/,
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const RayTracer */*rayTracer*/,
    ToneMappingContext *toneMapOptions,
    const RpkConfiguration *renderOptions)
{
    long long t;

    if ( outputStream == nullptr ) {
        return;
    }

    java::System::out.printf("Saving VRML model to file '%s' ... ", fileName);
    java::System::out.flush();
    t = java::System::nanoTime();

    if ( radianceMethod != nullptr
         && radianceMethod->className == GALERKIN
         && static_cast<const GalerkinRadianceMethod *>(radianceMethod)->getSolver().getTopCluster() != nullptr ) {
        if ( !renderOptions->isSmoothShading() ) {
            Logger::reportMessage("Batch", Logger::WARNING, "", "I assume you want a smooth shaded model ...");
        }
        RadianceModelWrl model;
        addGalerkinLeafFaces(
            static_cast<const GalerkinRadianceMethod *>(radianceMethod)->getSolver().getTopCluster(), *toneMapOptions, &model);
        const WrlDocument *document = model.toDocument(*scene->camera, renderOptions->isBackfaceCulling(), VSDK::EPSILON);
        // The element closes its stream: the caller's stream gets the bytes
        java::ByteArrayOutputStream text;
        FilePersistenceElement *target = new FilePersistenceElement(&text);
        const bool written = WriterWrl::writeDocument(*document, target, MODEL_SIGNIFICANT_DIGITS);
        delete target;
        delete document;
        if ( written ) {
            FilePersistenceElement::writeBytes(*outputStream, text.toByteArray(), static_cast<int>(text.size()));
        } else {
            Logger::reportMessage("Batch", Logger::ERROR, "batchSaveRadianceModel", "The VRML model can not be written");
        }
    }

    java::System::out.printf(
        "%g secs.\n",
        static_cast<double>(static_cast<double>(java::System::nanoTime() - t) / 1000000000.0));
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
        Scene::fitCameraClippingPlanes(scene->camera, scene->geometryList, epsilon);

        bool done = false;
        for ( int iterationNumber = 0;
              iterationNumber < batchOptions.getIterations() && !done;
              iterationNumber++ ) {
            java::System::out.printf("-----------------------------------\n"
               "radiance iteration %04d\n"
               "-----------------------------------\n\n", iterationNumber);

            done = radianceMethod->doStep(scene, renderOptions->isBackfaceCulling(), epsilon);

            java::System::out.flush();
            java::System::err.flush();

            java::System::out.printf("%s", radianceMethod->getStats());

            Scene::fitCameraClippingPlanes(scene->camera, scene->geometryList, epsilon);

            java::System::out.flush();
            java::System::err.flush();

            wasted_start = java::System::nanoTime();

            // With -save-last-only, the image and the model are saved only
            // after the last iteration (the last one asked for, or the one
            // after which the method is done)
            const bool lastIteration = done || iterationNumber == batchOptions.getIterations() - 1;
            const bool saveImage = batchOptions.isSaveLastOnly() ? lastIteration : !(iterationNumber % batchOptions.getSaveEvery());
            const bool saveModel = !batchOptions.isSaveLastOnly() || lastIteration;

            if ( saveImage && *batchOptions.getRadianceImageOutput() ) {
                radianceMethod->readSolution(scene, "the radiance image");
                const int n = static_cast<int>(strlen(batchOptions.getRadianceImageOutput())) + 1;
                char * const fileName = new char[n];
                std::snprintf(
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
                radianceMethod->readSolution(scene, "the radiance model");
                const int n = static_cast<int>(strlen(batchOptions.getRadianceModelOutput())) + 1;
                char * const fileName = new char[n];
                std::snprintf(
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

            wastedSecs += static_cast<double>(
                static_cast<double>(wasted_start - java::System::nanoTime()) / 1000000000.0);

            java::System::out.flush();
            java::System::err.flush();
        }
    } else {
        java::System::out.printf("(No world-space radiance computations are being done)\n");
    }

    if ( batchOptions.isTimingsEnabled() ) {
        java::System::out.printf("Radiance total time %g secs.\n",
                static_cast<double>(static_cast<double>(java::System::nanoTime() - startTime) / 1000000000.0) - wastedSecs);
    }

    #ifdef RAYTRACING_ENABLED
        if ( Batch::currentRayTracer != nullptr ) {
            java::System::out.printf("Doing %s ...\n", Batch::currentRayTracer->getName());

            startTime = java::System::nanoTime();
            if ( radianceMethod != nullptr && !Batch::currentRayTracer->usesDeviceSolution() ) {
                radianceMethod->readSolution(scene, "the raytracing method");
            }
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

            if ( batchOptions.isTimingsEnabled() ) {
                java::System::out.printf("Raytracing total time %g secs.\n",
                        static_cast<double>(static_cast<double>(java::System::nanoTime() - startTime) / 1000000000.0));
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
            java::System::out.printf("(No pixel-based radiance computations are being done)\n");
        }
    #endif

    java::System::out.printf("Computations finished.\n");
    Batch::currentRayTracer = nullptr;
}
